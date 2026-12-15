# Firmware downloads

The latest complete ESP32-S3 flash image is published automatically after a successful build of `main`:

https://github.com/asgarizadeh-byte/MK-SIGNAL-ESP32-S3-ILI9488-3.5inch/releases/latest/download/MK-SIGNAL-ESP32-S3-ILI9488-3.5inch-flash.bin

Upstream `K-Spade/ESP32-DIV` changes are checked daily and can also be checked with the **Upstream sync** workflow. A clean candidate is built before a pull request is merged. Conflicts are left in a review-only pull request; they are never resolved by choosing upstream versions of local display, touch, or UI customizations.

The firmware build does not use a serial port. A locally produced PlatformIO image can be packaged with:

```sh
python build-tools/package_firmware.py
```
