MK SIGNAL DIV V2.1 - V1.90 Stable
=================================

PACKAGE CONTENTS
----------------

ESP32-DIV/     Firmware source code
lib/           Pinned application libraries
Libraries/     Board-specific display configuration
vendor/        Pinned board-specific display and CC1101 libraries
build-tools/   Reproducible build and complete-image generation scripts
dist/          Ready-to-flash complete firmware image
platformio.ini PlatformIO project configuration
LICENSE        Project license

TARGET HARDWARE
---------------

MK SIGNAL ESP32 DIV V2.1 based on ESP32-S3 with 16 MB flash and 8 MB PSRAM.

CUSTOM DISPLAY AND PIN CONFIGURATION
------------------------------------

Display: ILI9488, 320 x 480, TFT rotation 2
TFT SPI: SCLK GPIO41, MOSI GPIO40, MISO GPIO39
TFT controls: CS GPIO17, DC GPIO16, RESET GPIO42, backlight GPIO7
Touch: XPT2046, CS GPIO18, shared TFT SPI, 2.5 MHz touch frequency
Touch profile: MSP3520_320x480_R2_T0; saved calibration is retained
microSD: CS GPIO10, MOSI GPIO11, MISO GPIO13, SCK GPIO12
Other configured pins: PN532 SS GPIO4; IR RX GPIO21, TX GPIO1

DOWNLOAD THE LATEST FIRMWARE
----------------------------

Open the custom repository's latest stable release:

  https://github.com/asgarizadeh-byte/MK-SIGNAL-ESP32-S3-ILI9488-3.5inch/releases/latest

Download MK-SIGNAL-ESP32-S3-ILI9488-3.5inch-flash.bin. To flash it on COM17
from PowerShell:

  py -m esptool --chip esp32s3 --port COM17 --baud 460800 write-flash 0x0 "$HOME\Downloads\MK-SIGNAL-ESP32-S3-ILI9488-3.5inch-flash.bin"

Change COM17 to the serial port used by your board. Close any serial monitor
before flashing.

UPSTREAM UPDATES
----------------

The repository checks K-Spade/ESP32-DIV main daily and supports manual runs.
Non-conflicting updates are built before the synchronization pull request is
merged and the firmware release is published. Conflicts are left for review.

CUSTOM EVIL PORTAL HTML
-----------------------

Place .html or .htm files (up to 4 MiB each) in /portals/ on the microSD. Large
pages are streamed in small chunks and do not need to fit in ESP32 RAM.
Select the page from WiFi > Evil Portal > HTML. Forms may submit URL-encoded
form data or JSON by POST to /login or another endpoint. Common identity field
names such as username, user, email, login, account and phone are supported;
password, pass, passwd, pwd and passphrase are accepted for the password. The
optional placeholders {{SSID}} and {{DEVICE_NAME}} are replaced when the portal
starts. JavaScript variables must still be transmitted with a form, fetch or
XHR request for the firmware to receive them.

BUILD REQUIREMENTS
------------------

- Windows 10 or Windows 11
- Python 3
- PlatformIO Core or the PlatformIO extension for Visual Studio Code
- Internet access on the first build to obtain the Espressif platform

BUILD THE COMPLETE IMAGE
------------------------

Install PlatformIO, then run these commands from this directory:

  python -m platformio run -e mk-signal-div-v2-1-stable
  python build-tools/package_firmware.py

The complete image will be created at:

dist\MK-SIGNAL-ESP32-S3-ILI9488-3.5inch-flash.bin
