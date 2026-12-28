#include "BoardConfig.h"
#if defined(RF_HUNTER_ADC_PIN)
#include "RFHunter.h"
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
#include "RFHunterPersianDisplay.h"
#endif
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <driver/adc.h>
#include <driver/gpio.h>
#include <esp_adc_cal.h>
#include <esp_wifi.h>
#include <soc/gpio_periph.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>
#if CONFIG_BT_ENABLED
#include <esp_bt.h>
#if CONFIG_BT_BLUEDROID_ENABLED
#include <esp_bt_main.h>
#endif
#endif

namespace {
static_assert(RF_HUNTER_ADC_PIN == 7 && BACKLIGHT_PIN != RF_HUNTER_ADC_PIN,
              "RF Hunter needs an independent GPIO7 ADC input");
constexpr adc1_channel_t kChannel = ADC1_CHANNEL_6;  // S3 GPIO7
constexpr uint32_t kSampleMs = 80;
constexpr uint32_t kBeepMs = 280;
constexpr uint16_t kLimitMv = 3100;
constexpr int kThresholdMin = 10, kThresholdMax = 500;
constexpr int kFineStep = 1, kCoarseStep = 10;
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
bool s_persian = true;  // Local to the passive RF Hunter session.
#endif
constexpr int kHistory = 66;
constexpr uint16_t kBackground = 0x0842, kPanel = 0x18E3, kMuted = 0x9CD3;
constexpr uint16_t kAccent = 0x5F4F, kWarning = 0xFEC0;

// ESP 2.1 carrier only. Excludes the display/touch bus, buzzer and ADC.
// Check the two GPIO banks, pulls, IO mux and peripheral output routes.
// A register check is NOT a measurement of voltage on the external rail.
constexpr uint8_t kCarrierPins[] = {1, 3, 4, 5, 6, 10, 11, 12, 13,
                                     14, 15, 21, 38, 47, 48};
bool carrierIsolated() {
  const uint64_t outputs = uint64_t(REG_READ(GPIO_ENABLE_REG)) |
                           (uint64_t(REG_READ(GPIO_ENABLE1_REG)) << 32);
  for (uint8_t p : kCarrierPins) {
    const uint32_t mux = REG_READ(GPIO_PIN_MUX_REG[p]);
    const uint32_t route = REG_READ(GPIO_FUNC0_OUT_SEL_CFG_REG + 4u * p);
    if ((outputs & (1ULL << p)) || (mux & (FUN_PU | FUN_PD)) ||
        ((mux & MCU_SEL_M) >> MCU_SEL_S) != PIN_FUNC_GPIO ||
        (route & (GPIO_FUNC0_OUT_SEL_M | GPIO_FUNC0_OEN_INV_SEL_M)) != SIG_GPIO_OUT_IDX)
      return false;
  }
  return true;
}

bool isolateCarrier() {
  gpio_config_t cfg{};
  for (uint8_t p : kCarrierPins) cfg.pin_bit_mask |= 1ULL << p;
  cfg.mode = GPIO_MODE_DISABLE;  // no output, no floating input buffer
  cfg.pull_up_en = GPIO_PULLUP_DISABLE;
  cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
  cfg.intr_type = GPIO_INTR_DISABLE;
  return gpio_config(&cfg) == ESP_OK && carrierIsolated();
}

bool wifiOff() {
  wifi_mode_t mode = WIFI_MODE_NULL;
  // NULL mode alone doesn't prove the Wi-Fi driver is stopped.
  return esp_wifi_get_mode(&mode) == ESP_ERR_WIFI_NOT_INIT;
}

bool bluetoothOff() {
#if CONFIG_BT_ENABLED
#if CONFIG_BT_BLUEDROID_ENABLED
  if (esp_bluedroid_get_status() != ESP_BLUEDROID_STATUS_UNINITIALIZED) return false;
#endif
  return esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_IDLE;
#else
  return true;
#endif
}

void stopRadios() {
  if (!wifiOff()) {
    WiFi.mode(WIFI_OFF);  // Keep the Arduino state in sync, preserve credentials.
    if (!wifiOff()) {
      // The driver can have been started outside the Arduino wrapper.
      esp_wifi_stop();
      esp_wifi_deinit();
    }
  }
#if CONFIG_BT_ENABLED
#if CONFIG_BT_BLUEDROID_ENABLED
  if (esp_bluedroid_get_status() == ESP_BLUEDROID_STATUS_ENABLED)
    esp_bluedroid_disable();
  if (esp_bluedroid_get_status() == ESP_BLUEDROID_STATUS_INITIALIZED)
    esp_bluedroid_deinit();
  if (esp_bluedroid_get_status() != ESP_BLUEDROID_STATUS_UNINITIALIZED) return;
#endif
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED)
    esp_bt_controller_disable();
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_INITED)
    esp_bt_controller_deinit();
#endif
}

bool quiet() {
  return wifiOff() && bluetoothOff() && carrierIsolated();
}

template <size_t N>
uint16_t median(uint16_t (&a)[N]) {
  static_assert(N % 2 == 1, "Use an odd sample count");
  for (size_t i = 1; i < N; ++i) {
    const uint16_t v = a[i];
    size_t j = i;
    while (j && a[j - 1] > v) {
      a[j] = a[j - 1];
      --j;
    }
    a[j] = v;
  }
  return a[N / 2];
}

struct Detector {
  esp_adc_cal_characteristics_t cal{};

  bool begin() {
    gpio_num_t gpio;
    return adc1_pad_get_io_num(kChannel, &gpio) == ESP_OK &&
           gpio == RF_HUNTER_ADC_PIN &&
           adc1_config_width(ADC_WIDTH_BIT_12) == ESP_OK &&
           adc1_config_channel_atten(kChannel, ADC_ATTEN_DB_11) == ESP_OK &&
           esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12,
                                    0, &cal) == ESP_ADC_CAL_VAL_EFUSE_TP_FIT;
  }

  bool readMv(uint16_t& mv) const {
    // Characterize once, then convert the median only. Ignore isolated spikes.
    uint16_t raw[9];
    for (int i = 0; i < 9; ++i) {
      const int sample = adc1_get_raw(kChannel);
      if (sample < 0 || sample > 4095) return false;
      raw[i] = uint16_t(sample);
      if (i != 8) delayMicroseconds(400);
    }
    const uint16_t mid = median(raw);
    if (mid == 0 || mid == 4095) return false;
    const uint32_t value = esp_adc_cal_raw_to_voltage(mid, &cal);
    if (!value || value > kLimitMv) return false;
    mv = uint16_t(value);
    return true;
  }
};

struct Meter {
  uint16_t baseline = 0;
  int32_t filteredQ8 = 0;
  uint16_t history[kHistory]{};
  int head = 0, count = 0;
  int threshold = 50;
  bool alarm = false;

  void zero(uint16_t mv) {
    baseline = mv;
    filteredQ8 = int32_t(mv) << 8;
    head = count = 0;
    alarm = false;
  }
  int voltage() const { return (filteredQ8 + 128) >> 8; }
  int level() const {
    const int delta = int(baseline) - voltage();  // AD8317 negative slope
    return delta > 0 ? delta : 0;
  }
  void setThreshold(int requested) {
    threshold = constrain(requested, kThresholdMin, kThresholdMax);
    alarm = level() >= threshold;
  }
  void push(uint16_t mv) {
    // Keep fractional mV across samples so small changes don't get stuck.
    filteredQ8 += ((int32_t(mv) << 8) - filteredQ8) / 4;
    const int delta = level();
    if (delta >= threshold) alarm = true;
    else if (delta <= threshold - 4) alarm = false;
    history[head] = uint16_t(delta);
    head = (head + 1) % kHistory;
    if (count < kHistory) ++count;
  }
  uint16_t point(int i) const {
    return history[(head + kHistory - count + i) % kHistory];
  }
  int scale() const {
    int peak = threshold;
    for (int i = 0; i < count; ++i)
      if (point(i) > peak) peak = point(i);
    for (int scale : {100, 250, 500, 1000, 2000, 3100})
      if (peak <= scale) return scale;
    return kLimitMv;
  }
};

enum class Page { Confirm, Zeroing, Live, InputError, Locked, Restore };
enum class Action { None, Start, Down, Up, Zero, Sound, Exit, Restart, Language, StepSize };

struct Button {
  int x, y, w, h;
  Action action;
  bool contains(int px, int py) const {
    return px >= x && px < x + w && py >= y && py < y + h;
  }
};

constexpr Button kStart{16, 344, 288, 54, Action::Start};
constexpr Button kMinus{16, 302, 70, 46, Action::Down};
constexpr Button kPlus{234, 302, 70, 46, Action::Up};
constexpr Button kStepSelector{94, 302, 132, 46, Action::StepSize};
constexpr Button kLanguage{248, 0, 56, 44, Action::Language};
constexpr Button kZero{16, 363, 140, 50, Action::Zero};
constexpr Button kSound{164, 363, 140, 50, Action::Sound};
constexpr Button kExit{16, 426, 288, 46, Action::Exit};
constexpr Button kReboot{16, 344, 288, 54, Action::Restart};

constexpr bool validTouchTarget(const Button& b) {
  return b.x >= 0 && b.y >= 0 && b.w >= 44 && b.h >= 44 &&
         b.x + b.w <= TFT_WIDTH && b.y + b.h <= TFT_HEIGHT;
}
static_assert(validTouchTarget(kLanguage) && validTouchTarget(kStepSelector) &&
              validTouchTarget(kStart) && validTouchTarget(kMinus) &&
              validTouchTarget(kPlus) && validTouchTarget(kZero) &&
              validTouchTarget(kSound) && validTouchTarget(kExit) &&
              validTouchTarget(kReboot), "RF Hunter touch targets must fit the screen");

Action hit(Page page, int x, int y) {
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
  if (kLanguage.contains(x, y)) return kLanguage.action;
#endif
  if (page == Page::Restore)
    return kReboot.contains(x, y) ? kReboot.action : Action::None;
  if (kExit.contains(x, y)) return kExit.action;
  if (page == Page::Confirm || page == Page::InputError)
    return kStart.contains(x, y) ? kStart.action : Action::None;
  if (page == Page::Live) {
    for (const Button* b : {&kMinus, &kPlus, &kStepSelector, &kZero, &kSound})
      if (b->contains(x, y)) return b->action;
  }
  return Action::None;
}

// Debounce both edges, reject a drag across buttons. Never block the radio
// guard while waiting for release or inherit the tap that opened the page.
class TouchTap {
 public:
  void reset() { *this = TouchTap{}; }

  Action poll(const RFHunterIO& io, Page page) {
    int x = 0, y = 0;
    const bool valid = io.readXY(x, y);
    const bool held = valid || io.touchDown();
    const uint32_t now = millis();
    if (held) {
      releasing_ = false;
      if (blocked_ || !valid) return Action::None;
      const Action target = hit(page, x, y);
      if (!pressed_) {
        pressed_ = true;
        candidate_ = target;
        since_ = now;
      } else if (target != candidate_) {
        candidate_ = Action::None;
      } else if (now - since_ >= 20u) {
        stable_ = true;
      }
    } else if (blocked_ || pressed_) {
      if (!releasing_) {
        releasing_ = true;
        sinceRelease_ = now;
      } else if (now - sinceRelease_ >= 35u) {
        const Action result = stable_ && !blocked_ ? candidate_ : Action::None;
        reset();
        blocked_ = false;
        return result;
      }
    }
    return Action::None;
  }

 private:
  Action candidate_ = Action::None;
  bool pressed_ = false, stable_ = false, releasing_ = false, blocked_ = true;
  uint32_t since_ = 0, sinceRelease_ = 0;
};

void center(TFT_eSPI& tft, const char* text, int x, int y, uint16_t color,
            uint8_t font = 2, uint16_t padding = 0) {
  if (!text) return;
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
  if (s_persian && rfHunterDrawPersianCentered(tft, text, x, y, color, kBackground, 288,
                                   font == 4 ? 33 : 26)) return;
#endif
  tft.setTextPadding(padding);
  tft.setTextColor(color, kBackground);
  tft.drawString(text, x, y, font);
  tft.setTextPadding(0);
}

void button(TFT_eSPI& tft, const Button& b, const char* label, bool active = false) {
  const uint16_t bg = active ? kAccent : kPanel;
  tft.fillRect(b.x, b.y, b.w, b.h, bg);
  tft.drawRect(b.x, b.y, b.w, b.h, active ? kAccent : kMuted);
  const uint16_t fg = active ? TFT_BLACK : TFT_WHITE;
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
  if (s_persian && rfHunterDrawPersianCentered(tft, label, b.x + b.w / 2, b.y + b.h / 2,
                                   fg, bg, b.w - 8, b.h - 8)) return;
#endif
  tft.setTextColor(fg, bg);
  tft.drawString(label, b.x + b.w / 2, b.y + b.h / 2, 2);
}

void header(TFT_eSPI& tft) {
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.fillScreen(kBackground);
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
  center(tft, "RF Hunter", 128, 23, TFT_WHITE, 4);
  button(tft, kLanguage, s_persian ? "EN" : "FA");
#else
  center(tft, "RF Hunter", 160, 23, TFT_WHITE, 4);
#endif
  tft.drawFastHLine(16, 44, 288, kMuted);
}

void drawPrompt(TFT_eSPI& tft, Page page, const char* error = nullptr) {
  header(tft);
  if (page == Page::Restore) {
    center(tft, "Measurement stopped", 160, 105, kWarning);
    center(tft, "Restore carrier power first", 160, 170, TFT_WHITE);
    center(tft, "Reboot returns to normal firmware", 160, 201, kMuted);
    button(tft, kReboot, "POWER RESTORED / RESTART", true);
    return;
  }
  if (page == Page::Locked) {
    center(tft, "Measurement blocked", 160, 90, kWarning);
    center(tft, error, 160, 148, TFT_WHITE);
    center(tft, "Check the hardware before retrying", 160, 186, kMuted);
  } else if (page == Page::Zeroing) {
    center(tft, "Measuring baseline...", 160, 165, kAccent, 4);
    center(tft, "Keep the sensor still", 160, 208, kMuted);
  } else {
    center(tft, "Wi-Fi / Bluetooth OFF", 160, 75, kAccent);
    if (page == Page::InputError) {
      center(tft, "ADC invalid or at limit", 160, 121, kWarning);
      center(tft, "Check VOUT and common ground", 160, 151, TFT_WHITE);
    } else {
      center(tft, "Switch off external modules", 160, 121, TFT_WHITE);
      center(tft, "Keep detector and display powered", 160, 151, kMuted);
    }
    center(tft, "Switch to center: both rails off", 160, 220, TFT_WHITE);
    center(tft, "Switch off PN532 separately", 160, 248, TFT_WHITE);
    center(tft, "Power-off is not auto-verified", 160, 276, kMuted);
    center(tft, "Then tap to set the baseline", 160, 304, kMuted);
    button(tft, kStart, "POWER CHECKED / START", true);
  }
  button(tft, kExit, "EXIT");
}

void drawThreshold(TFT_eSPI& tft, int threshold, int stepMv) {
  const Button& b = kStepSelector;
  const int cx = b.x + b.w / 2;
  tft.fillRect(b.x, b.y, b.w, b.h, kPanel);
  tft.drawRect(b.x, b.y, b.w, b.h, kMuted);
  tft.setTextColor(TFT_WHITE, kPanel);
  char text[16];
  snprintf(text, sizeof(text), "%d mV", threshold);
  const uint8_t font = tft.textWidth(text, 4) <= b.w - 8 ? 4 : 2;
  tft.drawString(text, cx, b.y + 14, font);
  const char* stepLabel = stepMv == kFineStep ? "STEP 1 mV" : "STEP 10 mV";
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
  if (s_persian && rfHunterDrawPersianCentered(tft, stepLabel, cx, b.y + 36,
                                               kMuted, kPanel, b.w - 8, 17)) return;
#endif
  tft.setTextColor(kMuted, kPanel);
  tft.drawString(stepLabel, cx, b.y + 36, 2);
}

void drawSound(TFT_eSPI& tft, bool on) {
  button(tft, kSound, on ? "RF SOUND ON" : "RF SOUND OFF", on);
}

void drawMeter(TFT_eSPI& tft, const Meter& m, bool sound, int stepMv) {
  header(tft);
  center(tft, "Wi-Fi / BLE OFF", 160, 60, kAccent);
  center(tft, "Rise above baseline", 160, 83, kMuted);
  tft.drawRect(16, 169, 288, 105, kMuted);
  center(tft, "Lower threshold = more sensitive", 160, 287, kMuted);
  drawThreshold(tft, m.threshold, stepMv);
  button(tft, kMinus, "-");
  button(tft, kPlus, "+");
  button(tft, kZero, "SET BASELINE");
  drawSound(tft, sound);
  button(tft, kExit, "EXIT");
}

// Erase only the previous trace. Unfilled history is blank, newest point
// on the right. The tick and readings use the same dynamic full scale.
constexpr int kLeft = 21, kTop = 175, kSpan = 277, kHeight = 92;
int plotX(int i) { return kLeft + i * kSpan / (kHistory - 1); }
int plotY(int mv, int scale) { return kTop + kHeight - mv * kHeight / scale; }

struct Chart {
  uint8_t y[kHistory]{};
  int count = 0, tick = 0;
  int lastMv = -1, lastScale = -1, lastLevel = -1;
  bool lastAlarm = false;

  void trace(TFT_eSPI& tft, uint16_t color) const {
    if (count == 1) tft.drawPixel(plotX(kHistory - 1), kTop + y[kHistory - 1], color);
    for (int i = kHistory - count + 1; i < kHistory; ++i)
      tft.drawLine(plotX(i - 1), kTop + y[i - 1], plotX(i), kTop + y[i], color);
  }

  void update(TFT_eSPI& tft, const Meter& m) {
    const int scale = m.scale();
    if (lastLevel != m.level() || lastAlarm != m.alarm) {
      char value[16];
      snprintf(value, sizeof(value), "%d mV", m.level());
      center(tft, value, 160, 112, m.alarm ? kWarning : kAccent, 4, 240);
      lastLevel = m.level();
      lastAlarm = m.alarm;
    }
    if (lastScale != scale || lastMv != m.voltage()) {
      char label[52];
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
      if (s_persian)
        snprintf(label, sizeof(label), "ADC %d mV | 0-%d mV", m.voltage(), scale);
      else
#endif
        snprintf(label, sizeof(label), "ADC %d mV    Plot 0-%d mV", m.voltage(), scale);
      center(tft, label, 160, 147, kMuted, 2, 288);
      lastScale = scale;
      lastMv = m.voltage();
    }
    tft.startWrite();
    trace(tft, kBackground);
    if (tick) tft.drawFastHLine(kLeft, tick, kSpan + 1, kBackground);
    count = m.count;
    tick = plotY(m.threshold, scale);
    for (int i = 0; i < count; ++i)
      y[kHistory - count + i] = uint8_t(plotY(m.point(i), scale) - kTop);
    tft.drawFastHLine(kLeft, tick, kSpan + 1, kMuted);
    trace(tft, kAccent);
    tft.endWrite();
  }
};

struct Session {
  TFT_eSPI& tft;
  const RFHunterIO& io;
  Detector adc;
  Meter meter;
  Chart chart;
  TouchTap tap;
  Page page = Page::Confirm;
  bool sound = false;
  bool locked = false;
  int stepMv = kFineStep;
  const char* promptMessage = nullptr;
  uint16_t reference[9]{};
  uint8_t collected = 0;
  uint32_t lastSample = 0, lastBeep = 0, lastRetry = 0;

  Session(TFT_eSPI& display, const RFHunterIO& controls) : tft(display), io(controls) {}

  void prompt(Page next, const char* message = nullptr) {
    io.stopSound();
    page = next;
    promptMessage = message;
    tap.reset();
    drawPrompt(tft, page, message);
  }

  void lock(const char* reason) {
    locked = true;
    sound = false;
    io.stopSound();
    isolateCarrier();
    stopRadios();
    lastRetry = millis();
    if (page != Page::Restore) prompt(Page::Locked, reason);
  }

  void begin() {
    io.stopSound();
    const bool isolated = isolateCarrier();
    stopRadios();
    if (!isolated || !quiet()) lock("Radio or GPIO shutdown failed");
    else if (!adc.begin()) lock("ADC setup / calibration failed");
    else prompt(Page::Confirm);
  }

  void sample() {
    const uint32_t now = millis();
    const bool zeroing = page == Page::Zeroing;
    if (now - lastSample < (zeroing ? 24u : kSampleMs)) return;
    lastSample = now;
    if (!quiet()) return lock("Radio or GPIO state changed");
    uint16_t mv = 0;
    const bool valid = adc.readMv(mv);
    if (!quiet()) return lock("Radio or GPIO state changed");
    if (!valid) {
      sound = false;
      prompt(Page::InputError);
      return;
    }
    if (zeroing) {
      reference[collected++] = mv;
      if (collected < 9) return;
      meter.zero(median(reference));
      chart = Chart{};
      page = Page::Live;
      tap.reset();
      drawMeter(tft, meter, sound, stepMv);
    } else {
      meter.push(mv);
      if (sound && meter.alarm && now - lastBeep >= kBeepMs) {
        io.beep();
        lastBeep = now;
      }
    }
    chart.update(tft, meter);
  }

  void step() {
    // Includes initial touch release, zeroing, held touches and exit prompt.
    if (!quiet()) {
      if (!locked) lock("Radio or GPIO state changed");
      else if (millis() - lastRetry >= 500u) {
        isolateCarrier();
        stopRadios();
        lastRetry = millis();
      }
    }

    const Action action = tap.poll(io, page);
    switch (action) {
      case Action::Language:
#if defined(MK_SIGNAL_RF_HUNTER_PERSIAN) && MK_SIGNAL_RF_HUNTER_PERSIAN
        s_persian = !s_persian;
        if (page == Page::Live) {
          drawMeter(tft, meter, sound, stepMv);
          chart = Chart{};
          chart.update(tft, meter);
        } else {
          drawPrompt(tft, page, promptMessage);
        }
#endif
        break;
      case Action::StepSize:
        stepMv = stepMv == kFineStep ? kCoarseStep : kFineStep;
        drawThreshold(tft, meter.threshold, stepMv);
        break;
      case Action::Exit:
        prompt(Page::Restore);
        return;
      case Action::Restart:
        io.stopSound();
        ESP.restart();
        return;
      case Action::Start:
      case Action::Zero:
        if (locked || !quiet()) return lock("Radio or GPIO state changed");
        collected = 0;
        prompt(Page::Zeroing);
        lastSample = millis();
        return;
      case Action::Down:
      case Action::Up:
        meter.setThreshold(meter.threshold + (action == Action::Down ? -stepMv : stepMv));
        drawThreshold(tft, meter.threshold, stepMv);
        chart.update(tft, meter);
        break;
      case Action::Sound:
        sound = !sound;
        if (!sound) io.stopSound();
        drawSound(tft, sound);
        break;
      default:
        break;
    }
    if (!locked && (page == Page::Zeroing || page == Page::Live)) sample();
  }
};
}  // namespace

[[noreturn]] void runRFHunter(TFT_eSPI& screen, const RFHunterIO& io) {
  Session session(screen, io);
  session.begin();
  for (;;) {
    session.step();
    io.pollSound();
    delay(5);
  }
}
#endif  // RF_HUNTER_ADC_PIN
