#include "BoardConfig.h"
#if defined(RF_HUNTER_ADC_PIN)
#include "RFHunter.h"
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_bt.h>
#include <esp32-hal-bt.h>
#include <driver/gpio.h>
#include "Touchscreen.h"
#include "utils.h"

namespace {
constexpr int kAdcPin = RF_HUNTER_ADC_PIN;
constexpr int kSamples = 9;
constexpr int kHistory = 66;
constexpr int kThresholdMin = 10;
constexpr int kThresholdMax = 500;
constexpr uint32_t kSampleMs = 80;
constexpr uint32_t kDrawMs = 160;
constexpr uint32_t kQuietCheckMs = 1000;
constexpr uint16_t kBackground = 0x0842;
constexpr uint16_t kPanel = 0x18E3;
constexpr uint16_t kMuted = 0x9CD3;
constexpr uint16_t kAccent = 0x5F4F;
constexpr uint16_t kWarning = 0xFEC0;

// All carrier signal lines from the ESP 2.1 wiring. No drives or pullups
// toward physically unpowered peripherals. TFT, touch and buzzer stay usable.
constexpr int kCarrierPins[] = {1, 3, 4, 5, 6, 10, 11, 12, 13,
                                14, 15, 21, 38, 47, 48};

struct Rect {
  int x, y, w, h;
  bool contains(int px, int py) const {
    return px >= x && px < x + w && py >= y && py < y + h;
  }
};

constexpr Rect kStart{16, 344, 288, 54};
constexpr Rect kMinus{16, 302, 70, 46};
constexpr Rect kPlus{234, 302, 70, 46};
constexpr Rect kZero{16, 363, 140, 50};
constexpr Rect kSound{164, 363, 140, 50};
constexpr Rect kExit{16, 426, 288, 46};
constexpr Rect kGraph{16, 169, 288, 105};

enum Action { None, Start, Minus, Plus, Zero, Sound, Exit };

void isolateCarrierPins() {
  for (int p : kCarrierPins) {
    const gpio_num_t gpio = static_cast<gpio_num_t>(p);
    gpio_set_direction(gpio, GPIO_MODE_INPUT);
    gpio_pullup_dis(gpio);
    gpio_pulldown_dis(gpio);
  }
  pinMode(kAdcPin, INPUT);
}

bool radiosOff() {
  wifi_mode_t mode = WIFI_MODE_NULL;
  const esp_err_t err = esp_wifi_get_mode(&mode);
  const bool wifiOff = err == ESP_ERR_WIFI_NOT_INIT ||
                       (err == ESP_OK && mode == WIFI_MODE_NULL);
#if defined(CONFIG_BT_ENABLED) && CONFIG_BT_ENABLED
  const bool btOff = esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_ENABLED;
#else
  const bool btOff = true;
#endif
  return wifiOff && btOff;
}

void shutDownInternalRadios() {
  WiFi.mode(WIFI_OFF);  // Do not erase saved credentials.
#if defined(CONFIG_BT_ENABLED) && CONFIG_BT_ENABLED
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED) {
    (void)btStop();
  }
#endif
}

void waitRelease() {
  // Do not carry the Tools-menu touch into the measurement screen.
  uint32_t releasedAt = 0;
  while (true) {
    if (isTouchDownDismiss()) {
      releasedAt = 0;
    } else {
      if (!releasedAt) releasedAt = millis();
      if (millis() - releasedAt >= 45u) return;
    }
    delay(8);
  }
}

Action hit(int x, int y, bool measuring, bool allowStart) {
  if (kExit.contains(x, y)) return Exit;
  if (!measuring) return allowStart && kStart.contains(x, y) ? Start : None;
  if (kMinus.contains(x, y)) return Minus;
  if (kPlus.contains(x, y)) return Plus;
  if (kZero.contains(x, y)) return Zero;
  if (kSound.contains(x, y)) return Sound;
  return None;
}

// Use the existing calibrated coordinates, not raw XPT2046 axes.
// A tap is accepted only after it stays in the same drawn rectangle and
// is released. Holding a finger cannot repeatedly activate a button.
class TouchTap {
 public:
  Action poll(bool measuring, bool allowStart) {
    int x = 0, y = 0;
    const bool down = readTouchXY(x, y);
    const uint32_t now = millis();
    if (down) {
      Action current = hit(x, y, measuring, allowStart);
      if (!pressed_) {
        pressed_ = true;
        candidate_ = current;
        since_ = now;
        stable_ = false;
      } else if (current != candidate_) {
        candidate_ = None;
        stable_ = false;
      } else if (candidate_ != None && now - since_ >= 25u) {
        stable_ = true;
      }
      releasedAt_ = 0;
      return None;
    }
    if (!pressed_ || isTouchDownDismiss()) {
      releasedAt_ = 0;
      return None;
    }
    if (!releasedAt_) releasedAt_ = now;
    if (now - releasedAt_ < 35u) return None;
    const Action result = stable_ ? candidate_ : None;
    pressed_ = stable_ = false;
    candidate_ = None;
    releasedAt_ = 0;
    return result;
  }

 private:
  bool pressed_ = false;
  bool stable_ = false;
  Action candidate_ = None;
  uint32_t since_ = 0;
  uint32_t releasedAt_ = 0;
};

void center(TFT_eSPI& tft, const char* text, int x, int y,
            uint16_t color, int font = 2) {
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(color, kBackground);
  tft.drawString(text, x, y, font);
}

void button(TFT_eSPI& tft, const Rect& r, const char* label, bool active = false) {
  const uint16_t bg = active ? kAccent : kPanel;
  tft.fillRoundRect(r.x, r.y, r.w, r.h, 7, bg);
  tft.drawRoundRect(r.x, r.y, r.w, r.h, 7, active ? kAccent : kMuted);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(active ? TFT_BLACK : TFT_WHITE, bg);
  tft.drawString(label, r.x + r.w / 2, r.y + r.h / 2, 2);
}

void header(TFT_eSPI& tft) {
  tft.fillScreen(kBackground);
  center(tft, "RF Hunter", 160, 23, TFT_WHITE, 4);
  tft.drawFastHLine(16, 44, 288, kMuted);
}

void prompt(TFT_eSPI& tft, bool verifiedOff) {
  header(tft);
  center(tft, verifiedOff ? "Wi-Fi / Bluetooth OFF" : "Radio shutdown not verified",
         160, 75, verifiedOff ? kAccent : kWarning);
  center(tft, "Switch OFF external module power", 160, 140, TFT_WHITE);
  center(tft, "Keep display and RF sensor powered", 160, 170, kMuted);
  center(tft, "GPIO7: analog input only", 160, 200, kMuted);
  center(tft, "Confirm isolation before sampling", 160, 230, kMuted);
  if (verifiedOff) button(tft, kStart, "POWER OFF - START", true);
  else center(tft, "Restart to leave this mode", 160, 375, kWarning);
  button(tft, kExit, "EXIT / RESTART");
}

uint16_t readMedianMv() {
  uint16_t samples[kSamples];
  for (int i = 0; i < kSamples; ++i) {
    const uint32_t reading = analogReadMilliVolts(kAdcPin);
    samples[i] = static_cast<uint16_t>(reading > 3300u ? 3300u : reading);
    delayMicroseconds(400);
  }
  for (int i = 1; i < kSamples; ++i) {
    const uint16_t value = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > value) {
      samples[j + 1] = samples[j];
      --j;
    }
    samples[j + 1] = value;
  }
  return samples[kSamples / 2];
}

uint16_t measureBaseline() {
  uint32_t total = 0;
  for (int i = 0; i < 12; ++i) {
    total += readMedianMv();
    delay(8);
  }
  return static_cast<uint16_t>(total / 12);
}

void drawControls(TFT_eSPI& tft, int threshold, bool sound) {
  tft.fillRect(12, 279, 296, 72, kBackground);
  center(tft, "Sensitivity (lower = more sensitive)", 160, 287, kMuted);
  char value[24];
  snprintf(value, sizeof(value), "%d mV", threshold);
  center(tft, value, 160, 325, TFT_WHITE, 4);
  button(tft, kMinus, "-");
  button(tft, kPlus, "+");
  button(tft, kZero, "SET BASELINE");
  button(tft, kSound, sound ? "SOUND ON" : "SOUND OFF", sound);
}

void drawMeterFrame(TFT_eSPI& tft, int threshold, bool sound) {
  header(tft);
  center(tft, "PASSIVE  |  Wi-Fi / BLE OFF", 160, 61, kAccent);
  center(tft, "Signal above baseline", 160, 87, kMuted);
  tft.drawRoundRect(kGraph.x, kGraph.y, kGraph.w, kGraph.h, 4, kMuted);
  drawControls(tft, threshold, sound);
  button(tft, kExit, "EXIT / RESTART");
}

void drawReadings(TFT_eSPI& tft, uint16_t mv, int level,
                  const uint16_t* history, int head, int threshold) {
  tft.fillRect(14, 97, 292, 63, kBackground);
  char line[48];
  snprintf(line, sizeof(line), "%d mV", level);
  center(tft, line, 160, 117, level >= threshold ? kWarning : kAccent, 4);
  snprintf(line, sizeof(line), "ADC %u mV  |  relative", static_cast<unsigned>(mv));
  center(tft, line, 160, 146, kMuted);

  const int left = kGraph.x + 5;
  const int top = kGraph.y + 5;
  const int width = kGraph.w - 10;
  const int height = kGraph.h - 10;
  tft.fillRect(left, top, width, height, kBackground);
  const int scale = kThresholdMax;
  const int ty = top + height - 1 - threshold * (height - 1) / scale;
  tft.drawFastHLine(left, ty, width, kMuted);
  int prevX = left;
  int prevY = top + height - 1;
  for (int i = 0; i < kHistory; ++i) {
    const int value = min(static_cast<int>(history[(head + i) % kHistory]), scale);
    const int px = left + i * (width - 1) / (kHistory - 1);
    const int py = top + height - 1 - value * (height - 1) / scale;
    if (i) tft.drawLine(prevX, prevY, px, py, kAccent);
    prevX = px;
    prevY = py;
  }
}

[[noreturn]] void restartDevice() {
  soundStop();
  ESP.restart();
  while (true) delay(1000);
}
}  // namespace

[[noreturn]] void runRFHunter(TFT_eSPI& tft) {
  soundStop();
  shutDownInternalRadios();
  isolateCarrierPins();
  analogReadResolution(12);
  analogSetPinAttenuation(kAdcPin, ADC_11db);

  bool quiet = radiosOff();
  bool measuring = false;
  bool sound = false;   // Audio is opt-in to reduce local electrical noise.
  int threshold = 50;
  uint16_t baseline = 0;
  uint16_t mv = 0;
  uint16_t history[kHistory]{};
  int head = 0;
  uint32_t lastSample = 0, lastDraw = 0, lastQuietCheck = 0, lastBeep = 0;
  TouchTap tap;
  prompt(tft, quiet);
  waitRelease();

  for (;;) {
    const uint32_t now = millis();
    if (now - lastQuietCheck >= kQuietCheckMs) {
      lastQuietCheck = now;
      // Refuse to measure if an internal radio is enabled again.
      if (!radiosOff()) {
        measuring = false;
        sound = false;
        soundStop();
        shutDownInternalRadios();
        isolateCarrierPins();
        quiet = false;
        prompt(tft, false);
        waitRelease();
      }
    }

    const Action action = tap.poll(measuring, quiet);
    if (action == Exit) restartDevice();
    if (action == Start && quiet && radiosOff()) {
      baseline = measureBaseline();
      mv = baseline;
      measuring = true;
      drawMeterFrame(tft, threshold, sound);
    }
    if (measuring) {
      if (action == Minus) {
        threshold = max(kThresholdMin, threshold - 10);
        drawControls(tft, threshold, sound);
      } else if (action == Plus) {
        threshold = min(kThresholdMax, threshold + 10);
        drawControls(tft, threshold, sound);
      } else if (action == Zero) {
        baseline = measureBaseline();
        mv = baseline;
        for (auto& sample : history) sample = 0;
        head = 0;
      } else if (action == Sound) {
        sound = !sound;
        if (!sound) soundStop();
        drawControls(tft, threshold, sound);
      }

      if (now - lastSample >= kSampleMs) {
        lastSample = now;
        const uint16_t raw = readMedianMv();
        mv = static_cast<uint16_t>((3u * mv + raw + 2u) / 4u);
        // AD8317's nominal VOUT slope is negative. Report only relative
        // change until this particular module has a measured RF calibration.
        const int level = max(0, static_cast<int>(baseline) - static_cast<int>(mv));
        history[head] = static_cast<uint16_t>(level);
        head = (head + 1) % kHistory;
        if (sound && level >= threshold && now - lastBeep >= 280u) {
          lastBeep = now;
          soundBeep(2700, 45);
        }
      }
      if (now - lastDraw >= kDrawMs) {
        lastDraw = now;
        drawReadings(tft, mv, max(0, static_cast<int>(baseline) - static_cast<int>(mv)),
                     history, head, threshold);
      }
    }
    soundPoll();
    delay(8);
  }
}

#endif  // RF_HUNTER_ADC_PIN
