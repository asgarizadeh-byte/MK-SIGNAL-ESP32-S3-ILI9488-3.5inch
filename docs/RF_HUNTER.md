# RF Hunter — passive RF measurement (ESP 2.1)

## Menu
Tools → RF Hunter. The main menu stays unchanged.

## Hardware
- ESP32-S3 DevKit N16R8, ILI9488 320 × 480, XPT2046 using the existing saved calibration.
- AD8317 VOUT to GPIO7 (ADC1); common ground. Verify the actual module output voltage with a meter before connecting it to the ESP32-S3 ADC. Never apply the module supply voltage to GPIO7.
- GPIO7 is reserved for ADC in this board configuration. Backlight must be wired independently of GPIO7. Firmware brightness control is intentionally inactive for this hardware profile.
- No physical potentiometer; tap − / + to change the relative alarm threshold, SET BASELINE to re-zero, and SOUND to enable or mute the existing buzzer.

## Quiet mode
The Tools dispatch asks the existing firmware to pause background radio tasks, then enters an exclusive measurement screen. It stops Wi-Fi and Bluetooth and places carrier signal pins in input/high-impedance mode. Measurement will not start until the internal radio-off status is verified and the operator confirms that the external module power has been physically cut. The software cannot sense physical external supply voltage. Confirm with a meter. The display, touch, ADC and optional buzzer remain active.

Exit requires an explicit restart. No radio is automatically restored while in the measurement screen. If an internal radio is detected as enabled during measurement, the screen stops measuring and requires a restart.

## Reading
The displayed ADC millivolts and baseline-relative increase are not calibrated dBm. The nominal AD8317 response is negative-slope; check with your own known test signal. Do not interpret aggregate RF power as the identity of a device or a protocol. The new implementation contains no packet capture, transmission or decoding.

## Bench checks
1. With the detector disconnected, confirm GPIO7 is not driven at boot or in other menus and that the backlight is independent.
2. Verify the detector output voltage and ground, then connect it.
3. Enter Tools → RF Hunter; check the confirmed internal radio-off status.
4. Physically cut the carrier module supply; verify the switched rail with a meter and then tap START.
5. Check baseline, sensitivity, touch bounds, sound toggle and reboot.
6. Verify Wi-Fi/Bluetooth remain off throughout measurement and that the external rail remains unpowered. The radio-off label is not a measurement of the external rail.
7. Test on hardware with a known benign signal and calibrate if absolute dBm is required.

The C++ component was syntax/logic-tested against a lightweight interface stub (median, radio state checks and touch boundaries/release). A full PlatformIO firmware build and real-board verification are still required.
