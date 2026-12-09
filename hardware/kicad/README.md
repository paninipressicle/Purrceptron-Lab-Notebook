# Purrceptron main board: KiCad schematic (rev B)

Open `purrceptron.kicad_pro` in KiCad (7 or newer). The top page links to six sheets:

| Page | File | What's on it |
| --- | --- | --- |
| 2 | charger.kicad_sch | USB-C, R33/R34 USB pads, BQ24074 charger, battery connector, LEDs, battery divider, test points |
| 3 | regulators.kicad_sch | LTC2955 power button controller, TPS63021 (3.3 V from SYS), TPS61023 (5 V from BAT) |
| 4 | control.kicad_sch | ESP32-S3 module, reset/boot buttons, DS3231M RTC with C30, I2C pull-ups |
| 5 | sensing.kicad_sch | LSM6DSO32 IMU, touch electrode resistors and connector |
| 6 | display_audio.kicad_sch | PCA9306 level shifter, LED face connector, MAX98357A amp, speaker |
| 7 | motion.kicad_sch | DRV8833 motor driver, motor connectors, tail servo |

Everything connects by net label name. Boxed labels are global (they appear on more than one page); plain labels stay on one page. The build sheet's 3V3 and 5V rails are the `+3V3` and `+5V` power symbols here. On the USB lines, `USB_C_DP`/`USB_C_DN` are the connector side of R33/R34 and `USB_DP`/`USB_DN` are the ESP32 side.

## Nothing to import

- Every symbol is stored inside the schematic files, so they open on any computer.
- Four symbols that KiCad doesn't ship (TPS63021, TPS61023, LTC2955-1, LSM6DSO32) are also in `purrceptron.kicad_sym`, which `sym-lib-table` adds to the project automatically.
- Every footprint is from KiCad's standard library and is already assigned, so Tools > Update PCB from Schematic works straight away. U1, U9 and U10 use the `_ThermalVias` versions of their exposed-pad footprints.

## Rev B changes

| Change | Why |
| --- | --- |
| U4 (5 V boost) and L2 now run from BAT instead of SYS | Motor and servo current no longer passes through the charger's battery switch, which cuts SYS for about 60 ms at roughly 2 A |
| C7 (10 uF) added on SYS at U3 | The TPS63021 datasheet uses two 10 uF input caps |
| C30 (0.1 uF) added at U6 VBAT | Local bypass for the RTC's VBAT pin, which sits on the battery rail |
| R33/R34 (0 R) added in USB D+/D- | Room for 22-33 R if USB is noisy; place them near U5 |
| J5 reordered to 1 SCL, 2 SDA, 3 GND, 4 5V | Matches the LED backpack header (C, D, -, +) |
| PWR_FLAGs on VINT and PCA_EN | Clears KiCad's "power input not driven" errors on those nets |

## How it was checked

- KiCad's exported netlist was compared pin by pin against the build sheet: all 79 intended nets match, and the only unconnected pins are the ones meant to be open.
- Every pin number on the four custom symbols, and on the stock symbols used (BQ24074, ESP32-S3-WROOM-1, DS3231M, PCA9306, MAX98357A, DRV8833, USB-C), was checked against the manufacturer datasheet.
- `gen/erc.py` runs KiCad's pin-type rules on the netlist (undriven power inputs, two outputs on one net, no-connect pins wired up, single-pin nets): no errors, no warnings. The KiCad 7 command line can't run the real ERC, so run Inspect > Electrical Rules Checker once you open the project.

## Check before layout

1. **TPS63021 (U3) footprint:** it uses KiCad's 3 x 4 mm DFN-14 with a 1.7 x 3.3 mm exposed pad. Compare that pad with TI's DSJ land pattern in the datasheet and adjust if it differs.
2. **LSM6DSO32 (U7) footprint:** confirm that pin 1 on KiCad's LGA-14 2.5 x 3 mm footprint lands where ST's package drawing puts it before ordering the stencil.
3. **J2 battery polarity:** pin 1 is +. Check your battery's red wire with a meter and swap the pins if needed.
4. **J8 and J9 motor pin order:** it follows the SparkFun ROB-28633 cable (1 GND, 2 A, 3 B, 4 VCC, 5 M-, 6 M+). Confirm it against the actual cable, and check the motor winding across pins 5 and 6 with an ohmmeter.
5. **J5 order:** confirm it against your backpack's silkscreen (C, D, -, +).

## Regenerating

The schematic is produced by `gen/build.py` from the part list in `gen/design.py`. Running `python3 gen/verify.py <netlist>` repeats the pin-by-pin check and `python3 gen/erc.py <netlist>` repeats the rule check. Once you start editing in KiCad, keep editing in KiCad; rerunning the generator would overwrite your changes.
