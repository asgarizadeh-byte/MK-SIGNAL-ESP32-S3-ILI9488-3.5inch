#pragma once

// Select the hardware target.
// Leave all lines commented to use the ESP32-DIV V2 wiring.

// #define BOARD_CYD
// #define BOARD_ESP32_DIV_V1
#define BOARD_ESP32_DIV_V2

// Set to 0 to hide the on-screen touch nav bar (5 footer buttons).
// Touch button input will still work when this is disabled.
#define TOUCH_BUTTON_CUE_ENABLED 1

// Optional fixed PCF8574 I2C address (0x20-0x27). Leave commented for auto-detect.
//#define pcf_ADDR 0x20

#if defined(BOARD_ESP32_DIV_V2)
#ifndef TFT_WIDTH
#define TFT_WIDTH  320
#endif
#ifndef TFT_HEIGHT
#define TFT_HEIGHT 480
#endif
#define TFT_ROTATION 2
// TOUCH_SHARES_TFT_SPI selects the legacy SD path in MK. Keep its default.
#define XPT2046_CS   18
#define XPT2046_MOSI 40
#define XPT2046_MISO 39
#define XPT2046_CLK  41
#define XPT2046_IRQ  255
#define TOUCH_ROTATION 0
#define TOUCH_PROFILE_ID "MSP3520_320x480_R2_T0"
#define TOUCH_X_MIN 3570
#define TOUCH_X_MAX 579
#define TOUCH_Y_MIN 3663
#define TOUCH_Y_MAX 407
// ESP 2.1: backlight is wired independently; GPIO7 must never be driven.
#define MK_SIGNAL_FIXED_BACKLIGHT 1
#define BACKLIGHT_PIN -1
#define RF_HUNTER_ADC_PIN 7
// Persian labels are enabled for the passive RF Hunter screen only.
#define MK_SIGNAL_RF_HUNTER_PERSIAN 1
#define PN532_SS 4
#define SD_MISO 13
#define SD_CS 10
#define SD_CS_PIN 10
#define IR_RX_PIN 21
#define IR_TX_PIN 1
// No external addressable LED is fitted to the ESP 2.1 board.
#define MK_SIGNAL_EXTERNAL_NEOPIXEL_PRESENT 0
#define MK_SIGNAL_GPS_PRESENT 0
#define MK_SIGNAL_PCF8574_PRESENT 0
// shared.h respects this override before selecting its V2 defaults.
#define HAS_PCF8574_BUTTONS MK_SIGNAL_PCF8574_PRESENT
// Never assign an external LED strip to the IR TX pin.
#define NEOPIXEL_PIN -1
#define NEOPIXEL_NUM 0
#define SD_CD 38
#define ESP32DIV_BOARD_NAME "MK SIGNAL ESP 2.1"
#if NEOPIXEL_PIN != -1 || NEOPIXEL_NUM != 0
#error "ESP 2.1 has no external NeoPixel strip"
#endif
#if SD_CD != 38
#error "ESP 2.1 reserves GPIO38 for SD card detect"
#endif
// Protect the dedicated display and ADC assignments for this board profile.
#if BACKLIGHT_PIN != -1 || RF_HUNTER_ADC_PIN != 7
#error "ESP 2.1 requires fixed backlight and GPIO7 reserved as ADC input"
#endif
#if IR_TX_PIN != 1
#error "ESP 2.1 reserves GPIO1 for IR TX"
#endif
#define TOUCH_USES_TFT_SPI 1
#define TOUCH_SWAP_AXES 1
// MK stores Y in bottom, top order. Calibration targets are inset.
#define TOUCH_CAL_INSET 20
#endif
#if !defined(BOARD_ESP32_DIV_V2) && !defined(BOARD_CYD) && !defined(BOARD_ESP32_DIV_V1)
#define BOARD_ESP32_DIV_V2
#endif
