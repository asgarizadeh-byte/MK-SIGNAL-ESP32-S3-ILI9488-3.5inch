# RF Hunter on ESP 2.1

Open **Tools → RF Hunter**. The menu pauses background work and hands the existing calibrated touch and buzzer callbacks to an exclusive, receive-only measurement screen.

## Hardware and switching

- ESP32-S3 DevKit N16R8, ILI9488 320 × 480 at rotation 2, XPT2046 rotation 0. Keep the saved MSP3520 calibration. GPIO2 remains the existing buzzer. No potentiometer.
- The backlight must be independent of GPIO7. Check VOUT and common ground before connecting the AD8317 measurement output to GPIO7 (ADC1 channel 6). Use the [S3 ADC range](https://docs.espressif.com/projects/esp-idf/en/v4.4.5/esp32s3/api-reference/peripherals/adc.html) for 11 dB attenuation, up to 3100 mV. Do not feed the module supply into the ADC.
- Enter the screen before cutting external power. Wait for the shutdown check. Physically cut the carrier supply, measure both switched rails against ground (27 and 29), then tap **RAILS OFF / START**. A two-position selector that powers one bank or the other cannot do this by itself. Keep the detector, ESP, TFT and touch powered.
- To leave, press **EXIT**. Restore carrier power before confirming **POWER RESTORED / RESTART**. The normal firmware may drive those lines at boot.

## What is checked

The screen requests Wi-Fi and Bluetooth shutdown. It requires the Wi-Fi driver to be uninitialized, the Bluetooth controller idle and the configured Bluedroid host uninitialized. It disables digital I/O, interrupts and internal pulls on the 15 carrier signal pins and checks digital output enables, pulls, multiplexer and output routes. Checks run in the screen loop and before and after each ADC group, including baseline collection. A detected change stops measurement, mutes the buzzer and locks out further sampling until restart. A held touch cannot block the checks.

Polling cannot exclude transients between checks. Register readback cannot verify external voltage or prevent current from other powered devices, external pull-ups or shared buses. Verify physical isolation on the board, including the SD bus.

## Reading the display

The S3 ADC uses eFuse calibration. Nine raw readings form one median. The median of nine groups establishes the reference. In live mode the smoothed voltage uses a 1/4 update weight and the level is the positive drop from that reference, in mV. This assumes the [AD8317 measurement configuration](https://www.analog.com/en/products/ad8317.html) with a negative slope. This is a relative indicator, with no calibrated RF power or frequency readout. A rail median, invalid ADC sample or missing calibration blocks the reading. A floating input can still look plausible.

- **SET BASELINE** clears history and remeasures the reference.
- **− / +** changes the alarm threshold from 10 to 500 mV in 10 mV steps. A lower threshold is more sensitive. The alarm clears 4 mV below threshold.
- **SOUND** defaults to off. The trace shows up to 66 real samples at a nominal 80 ms interval, newest on the right, with a labeled automatic scale. Brief pulses between samples can be missed.

## Verification scope

An isolated PlatformIO build linked the RF Hunter code and the relevant Tools dispatch with Arduino-ESP32 2.0.10, espressif32 6.9.0, an ESP32-S3 16 MB / qio_opi fixture and public TFT_eSPI 2.5.43. Touch, audio and menu integration points were simulated. The fixture is for validation only. Twelve host test groups covered isolation failures and reactivation, ADC limits, baseline outliers, threshold hysteresis, touch bounds, release/drag, timer rollover and chart history. No full firmware build or board test was performed.

Check actual touch targets, buzzer, supply isolation, RF silence, ADC versus a meter, response to a known source and normal startup after exit on hardware.
