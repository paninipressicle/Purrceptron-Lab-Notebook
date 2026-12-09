# Neel Rajesh: Lab Notebook

**Purrceptron, ECE 445 Fall 2026, Team 34**
Role: schematic, part selection and ordering, firmware; PCB bring-up and testing with Megna.

Compiled December 7, 2026 from the team's dated records: chat history, file dates, the design document, the progress report, and the bring-up log. Where a record shows only the week, the entry uses a day in that week.

---

## 2026-09-28: Proposal revision, 5 V rail

**Objectives**
- Add a 5 V rail to the proposal for the face, servo, and motor driver.

**Record**
- The HT16K33 face driver needs 4.5 V to 5.5 V, so a boost converter now makes 5 V from the battery for the face, servo, and DRV8833.
- Added a PCA9306 level shifter, because the HT16K33 at 5 V needs 3.5 V high levels on I2C.
- Added EN5 from the ESP32-S3 so the firmware can switch off every actuator at once.
- Added a firmware rule that the tail never moves while the wheels run, to keep the battery voltage up.

**Next:** schematic and design document.

---

## 2026-10-02: Schematic, pin map, design document

**Objectives**
- Finish the schematic and pin assignments for the design document.

**Record**
- Six sheets matching the design blocks: charger, regulators, control, sensing, display and audio, motion. Global labels connect sheets, so each page reads on its own.
- The TPS63021, TPS61023, LTC2955-1, and LSM6DSO32 had no KiCad symbols, so I drew them from each datasheet's pin table into the project library.
- Built the sheets from a Python part list (`hardware/kicad/gen/`). Checked the exported netlist pin by pin against the intended connection list: all 79 nets matched, and the only unconnected pins were the intended ones. The rule check found no errors.
- Pin map chosen around the strapping pins. IO45 (must be low at boot) drives the DRV8833 sleep input and IO46 drives EN5, so their pull-downs keep every actuator off until the firmware runs. Touch pads on channels 7 to 14 leave IO1 and IO2 for I2C. Encoders on the JTAG pins, since debugging uses USB.

| Function | GPIO |
|---|---|
| I2C SDA, SCL | 1, 2 |
| Servo, battery sense | 3, 4 |
| PWR_INT, PWR_KILL | 5, 6 |
| Touch pads 1 to 8 | 7 to 14 |
| I2S BCLK, LRCLK, DOUT | 15, 16, 17 |
| IMU interrupt | 18 |
| Left motor, right motor | 21, 47; 48, 38 |
| Encoders L A/B, R A/B | 39, 40, 41, 42 |
| Motor sleep, EN5 | 45, 46 |

- Wrote the control, sensing, and software sections of the design document (`docs/design_document.pdf`).

---

## 2026-10-05: Design review

**Record**
- Design review with the team. Prepared by going through the document section by section: why the 3.3 V rail needs a buck-boost (the cell crosses 3.3 V as it discharges), why the 5 V boost runs from the battery, what the 5.1 kΩ CC resistors do, how the LTC2955 turns a press into a save request, and how the CRC-16 and RTC let the pet restore its state.
- Open items to settle after the review: define the "big mood change" that triggers a save, decide whether two save copies are kept, and make sure the amplifier is off while the pet is off.

---

## 2026-10-07: Revision B schematic

**Objectives**
- Make the schematic changes before the PCB order.

**Record**
- U4 and L2 moved from SYS to BAT. The charger briefly cuts SYS at about 2 A, so a motor start could have reset the pet.
- C7 (10 µF) added on SYS at U3, matching the datasheet's two input capacitors.
- C30 (0.1 µF) at the RTC's VBAT pin.
- R33 and R34 (0 Ω) in USB D+ and D− for later series resistors.
- J5 reordered to SCL, SDA, GND, 5 V to match the LED backpack.
- Power flags on VINT and PCA_EN.

---

## 2026-10-08: PCB order

**Record**
- PCB ordered with the team from the revision B layout.

---

## 2026-10-12: ESP32-S3 development board setup

**Objectives**
- Get code onto the ESP32-S3 development board for the touch tests.

**Record**
- Installed the Espressif ESP32 core (3.3.x) in the Arduino IDE and selected ESP32S3 Dev Module.
- First uploads failed: "Failed to connect to ESP32-S3: No serial data received." The Serial Monitor showed "Not connected."

---

## 2026-10-13: Development board USB

**Record**
- The board showed up as "Unknown USB Device (Device Descriptor Request Failed)" on one port and as COM4 on another.
- Fix: download mode (hold BOOT, tap RESET), upload over COM4, and USB CDC On Boot enabled so serial output appears over the built-in USB.

---

## 2026-10-14: Parts orders and substitutions

**Objectives**
- Place the DigiKey order and replace parts that went out of stock after the PCB was fixed.

**Record**
- LSM6DSO32TR showed 0 in stock with a December 28 restock date, and the LSM6DSOXTR alternative July 2027. Chose the LSM6DSOTR: same package, pins, and WHO_AM_I (0x6C), ±16 g instead of ±32 g, still far above the ±4 g used for lift detection.
- Replaced an out-of-stock 10 µF 16 V capacitor with a 25 V part and an obsolete 22 µF part with a current one, both in the same 0805 or 1206 footprint.
- Checked the ECE Supply Center catalog for parts we could get in house.
- Final split:

| Source | Supplied | Charged to budget |
|---|---|---|
| DigiKey (department order) | 29 lines: ICs, inductors, connectors, specialty passives | $118.32 |
| Course order form | 13 lines, 87 parts: ESP32-S3 module, 0805 resistors and capacitors | $0 |
| E-Shop drawers | 100 µF tantalum capacitors, status LEDs | $0 |
| Mouser (team paid) | motion sensor substitute, speaker, replacement power chips | outside budget |

- Other substitutions: N16R8 module to N16 (no PSRAM; the firmware fits in internal SRAM) and 470 Ω touch resistors to 499 Ω.

---

## 2026-10-16: Touch through a printed wall, power test firmware (with Megna)

**Objectives**
- Confirm the touch channels can sense a finger through the shell wall.
- Write the power test firmware for the PCB.

**Record**
- Tested touch on the development board with bare copper tape, then with the tape behind a 2 mm printed wall. On the ESP32-S3 a touch raises the reading. In both cases a fingertip raised it well above the untouched baseline. We did not keep the raw readings.
- Estimated the through-wall signal for about 1 cm² of fingertip, with published PLA permittivities of 1.51 and 2.75:

  **(1)** C_f = ε0 εr A / d = (8.85 pF/m)(1.5 to 2.75)(1 cm²) / 2 mm ≈ 0.7 to 1.2 pF

  About a picofarad, much smaller than bare tape, so thresholds must come from readings on the PCB in the shell. A 1.5 mm wall would raise it by a third.
- Power test firmware (`firmware/tests/pcb_power_test`): `5` toggles EN5, `k` pulses KILL low, `?` prints status, and PWR_INT presses print automatically.

---

## 2026-10-22: Mood model, flash saving, real-time clock

**Objectives**
- Implement the mood model and the saved-state format.
- Read the DS3231M and compute the time off.

**Record**
- Each interaction moves mood, energy, and attachment by a bounded step, clamped to 0 to 100. While off, each value relaxes toward a resting value:

  **(2)** x(t) = x_rest + (x0 − x_rest) e^(−t/τ)

- Saved state is one 10-byte block: mood, energy, attachment (bytes 0 to 2), byte 3 (later a save counter), RTC time in Unix seconds (bytes 4 to 7), CRC-16 of bytes 0 to 7 (bytes 8 and 9). Stored with the ESP-IDF NVS library.
- Save policy: button press, low battery, large mood change, otherwise at most every 10 minutes (about 144 routine writes per day).
- RTC code reads the time registers over I2C and converts to Unix seconds, so the time off is one subtraction. The oscillator stop flag marks a clock that lost power.

---

## 2026-10-28: Parts checklist

**Record**
- Made a checklist of every part with its reference designators, source, and status (have it or ordered) so assembly could start as soon as the board arrived (`Purrceptron_Parts_Checklist.xlsx`).
- Most DigiKey parts were in hand; the replacement 10 µF capacitors and the face were still on order.

---

## 2026-11-02: PCB bring-up and actuator tests (with Megna)

**Objectives**
- Program the ESP32-S3 on our board, check every I2C device, and drive every actuator.

**Record**
- U3 did not regulate (see Megna's notebook), so a bench supply fed 3.3 V into TP3 (0.5 A limit) and 5 V into TP4, grounds at TP5.
- The USB port connected and dropped repeatedly because the blank module was boot-looping. Download mode gave a stable port, and the flash was erased and programmed. Settings: ESP32S3 Dev Module, 16 MB flash, PSRAM disabled, USB CDC on boot.
- I2C scan at 100 kHz (`firmware/tests/i2c_bringup`): 0x68 (RTC), 0x6A (motion sensor), and 0x7E, the LSM6DSO's I3C broadcast address. WHO_AM_I read 0x6C. The RTC seconds register advanced on every read.
- Battery reading on IO4: 3.95 V on the BAT net with no battery connected (the charger's output).
- Servo (`firmware/tests/pcb_servo_test`): 1000, 1500, and 2000 µs pulses at 50 Hz reached both ends and the center every cycle. LEDC at 14 bits:

  **(3)** D = t_p (2^N − 1) / T = 1500 µs × 16 383 / 20 000 µs = 1228

- Motors at 60% duty with the wheels off the table, encoder rates logged every 0.5 s (Figure 1). Both encoders count up forward and down in reverse.

![Figure 1](encoder.png)

*Figure 1. Encoder edge rate of each wheel through the drive pattern at 60% duty, wheels off the table.*

| Direction | Left (RPM) | Right (RPM) | Left (m/s) | Right (m/s) |
|---|---|---|---|---|
| Forward | 245 | 262 | 0.41 | 0.44 |
| Backward | 251 | 266 | 0.42 | 0.45 |

  Left is within 2% of the expected 250 RPM (60% of 417 RPM); right runs 6% to 7% faster. 60% is more than twice the 0.2 m/s limit. After a stop command the wheels kept turning 200 to 240 edges because of the 240 ms ramp, so a pick-up must brake at once.
- Speaker (`firmware/tests/meow_test`): four synthesized meows played clearly. Each glides its pitch (about 450 Hz to 800 Hz to 420 Hz over 0.7 s) through six harmonics with a 5.5 Hz vibrato.
- Bug: the motor and tail sketch ran only while the Serial Monitor was open, because USB serial blocks prints when nothing reads them. Setting the transmit timeout to zero fixed it; added to every sketch.
- Silkscreen labels for R9/R10 and R12/R14 overlap, so those parts were located from the PCB file.

---

## 2026-11-03: Progress report

**Record**
- Submitted the individual progress report (`docs/progress_report_neel.docx`).
- Firmware architecture: react at touch onset, classify afterward, because a tap cannot be identified until the finger lifts (up to 300 ms) and a hold takes more than 1 s.

![Figure 2](states.png)

*Figure 2. Firmware states. The first reaction starts at touch onset; a lift goes straight to the picked-up state.*

---

## 2026-11-04: LED face order

**Record**
- The planned face boards could not be sourced. Ordered the Adafruit 2041 instead: one 16 × 8 amber matrix on a single HT16K33 backpack, same 0x70 address and driver.

---

## 2026-11-30: Power chip replacement (with Megna)

**Objectives**
- Fit the replacement U2, U3, and U4 and verify U2.

**Record**
- U2 replaced and verified: SW1 raises EN (3.72 V on USB), and U2 times out correctly when 3.3 V does not come up.
- Second U3 never regulated. U4 placed; diode check confirmed its orientation.
- Updated `firmware/tests/pcb_power_test` for the checks.

---

## 2026-12-01: Third U3 and the fix procedure (with Megna)

**Objectives**
- Find out whether U3 or its connections are at fault.

**Record**
- Removed the second U3. Continuity checks: pins 10, 11, and 13 beep to TP2; pin 14's pad (PG, unused) was gone.
- Soldered the third U3 just after midnight. L1 checked through pin 7 to pin 8. Pin 12 reaches U2 pin 7, and TP2 reaches U2 pin 6.
- Result: with nothing on TP3, tapping SW1 makes TP3 jump and fall back to 0 V within about 0.5 s, and U2 then turns EN off because KILL never rises. With the bench at 3.00 V on TP3, SW1 lifts it to 3.15 V, so U3 delivers some current. SYS reads 4.4 V on USB.
- Burnt flux blocked the probe on several pads; isopropyl alcohol cleaned it.
- That afternoon, wrote up the diagnosis and a fix procedure: a 10 µF capacitor at U3's SYS pins, then a 0.1 µF at VINA, and an AP2112K-3.3 bypass as the fallback.

---

## 2026-12-03: EN5, U4, and demo power (with Megna)

**Record**
- `firmware/tests/en5_pin_test` toggles IO46 to check the EN5 line to U4.
- U4 put out 5.6 V instead of 4.95 V and then overheated; the second U4 also failed (details in Megna's notebook).
- Demo power: a jumper feeds USB VBUS to the 5 V rail, and a linear regulator on a breadboard makes 3.3 V from USB.
- `firmware/tests/servo_test`: sweep test for the tail servo.

---

## 2026-12-04: Face, motors in the shell, full firmware

**Objectives**
- Bring up the LED face and drive the pet in its shell.
- Integrate everything into one firmware.

**Record**
- Face (`firmware/tests/led_test`): HT16K33 at 0x70 through the PCA9306. The matrices could be mounted in any orientation, so `FACE_ORIENT` (4 bits: transpose, flip left-right, flip top-bottom, swap eyes) is picked with the `o` command until test letters read correctly.
- Motors in the shell (`firmware/tests/motor_spin`): on the floor the pet barely moves below 100% duty, and the right motor is weaker. The N20s are rated for 12 V and run here from 5 V. Moves now run at full power and stop each wheel by encoder distance, then brake.
- Full firmware assembled (`firmware/purrceptron`): touch classifier, mood model, saving, IMU, face scheduler, audio task on the second core, wheels, tail.
- 11 expressions drawn as 8 × 8 bitmaps (Figure 3).

![Figure 3](faces.png)

*Figure 3. The 11 eye expressions, rendered from the firmware bitmaps.*

- Wrote the final demo handout (`docs/final_demo_handout.pdf`).

---

## 2026-12-05: Final firmware changes

**Objectives**
- Remove false touches and finish the demo behavior.

**Record**
- With one fixed threshold, the pet registered touches with nobody touching it: some pads drifted, and the pet's own motors, servo, and speaker shifted the readings. Replaced it with per-pad adaptive detection:
  - median-of-3 and smoothing filter per pad
  - baseline that follows slowly (α = 0.001, a 10 s time constant at 10 ms) and freezes while touched or while the pet's own parts move
  - threshold per pad = largest of 5× jitter, 3× drift, learned noise under each mix of wheels, tail, and speaker, and 1% of baseline
  - rejection of slow creep, rises shared by untouched pads, crosstalk from a neighboring pad, and pads stuck on for 60 s
  - three readings to confirm a touch, five while the wheels or tail move
- Tail disabled in firmware (`ENABLE_TAIL = false`) while the tail's epoxy cures.
- Idle side-to-side attention moves added for each mood.
- Clock commands: `T` shows the RTC, `T2026-12-04 15:30:00` sets it, and `e30` simulates 30 minutes off through the real restore path.
- Worst-case first reaction from the loop timing:

  **(4)** t_react ≤ k T_s + N / f_s = 5 × 10 ms + 256 / 22 050 Hz = 61.6 ms

- Expected restores from mood 80, energy 40, attachment 50 (Equation 2): 30 min gives 75.4, 48.8, 49.8; 2 h gives 65.4, 65.3, 49.2; 24 h gives 50.0, 80.0, 42.1.

---

## 2026-12-07: Tail check, results, presentation, report

**Record**
- The tail did not move after the epoxy cured. Wrote a standalone servo check (GPIO 3, 50 Hz, 14 bits, turns on EN5, keeps the motors asleep, sweeps 40° each way). The main firmware still had `ENABLE_TAIL = false`, the likely cause; set it to `true` once the epoxy has fully cured.
- Final demo results on USB power (presentation slide 8): 15 of 17 functional requirements met; the 5 V boost failed (P2) and the low-battery save was not tested (P5) because the pet never ran from its battery.
- Made the test result images for the final presentation (`docs/images/test_results.png`, `docs/images/what_failed.png`) and wrote the final report (`docs/final_report.pdf`).
- Next: AP2112K-3.3 on a SOT-23 breakout for 3.3 V and an Adafruit MiniBoost for 5 V, so the pet runs from its battery; then test the low-battery save and the battery reading.
