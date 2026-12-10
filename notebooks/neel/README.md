# Neel Rajesh: Lab Notebook

**Purrceptron, ECE 445 Fall 2026, Team 34**
Role: schematic, part selection and ordering, firmware; PCB bring-up and testing with Megna.

Compiled December 7, 2026 from the team's dated records: chat history, file dates, the design document, the progress report, and the bring-up log. Entries marked (approximate) were dated from the weekly schedules in the progress reports and the final report: the work happened in that week, but the exact day was not recorded. Test results are the ones reported in the final report (`docs/final_report.pdf`, Appendix A); instrument settings that were not written down at the time are marked as not recorded. Weekly TA check-ins with Denghan Xiong were on Wednesdays: we met in person when we had open questions or a detail to discuss, and otherwise sent our progress by email. Each check-in entry lists the progress we reported and the open items that week; which weeks were in person and the TA's replies were not written down at the time, except where an entry notes his feedback.

**AI use:** I used an AI assistant to help plan the firmware's state machine and touch classification logic, and to help debug problems during bring-up and testing. I reviewed, modified, and tested all of the resulting code on the hardware myself, and the final design decisions are my own.
---

## 2026-09-03 (approximate): Project idea and request for approval

**Objectives**
- Agree on a project idea with Megna and Vinny and submit the request for approval.

**Record**
- Idea: a hand-sized robot pet for people who cannot keep a real one. It reacts to how it is touched and remembers how it has been treated, so the same touch gets a warmer response from a pet that is handled every day than from one that has been ignored.
- The first idea also had a camera on the pet (dropped after TA feedback on September 16). No microphone or network.
- My area: microcontroller, schematic, and firmware.
---

## 2026-09-10 (approximate): Microcontroller options; team contract

**Objectives**
- Pick a microcontroller family for the proposal.
- Sign the team contract.

**Record**
- Needs: I2C for the clock, motion sensor, and face; I2S for audio; hardware PWM for servos and motors; enough GPIO for the touch controller interrupt, encoders, and power signals; a second core so audio never delays sensing.
- Chose an ESP32 module for the proposal (ESP32-WROOM-32): it has all of the above, and Wi-Fi and Bluetooth can stay off.
- Touch sensing planned on an MPR121 capacitive touch controller over I2C, with its own interrupt line.
- Signed the team contract.
---

## 2026-09-16: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Project approved; proposal sections in progress: power (Megna), block diagram and requirements (Neel), mechanical and safety (Vinny).
- Open items: Scope of the high-level requirements for the proposal.
- TA feedback: a camera on the pet was not feasible in the time we had, so we dropped it from the plan. The pet senses only touch and motion, which also means no user data ever leaves the device. Looking back, we would not have had time to add it.
---

## 2026-09-17 (approximate): Proposal: block diagram and requirements

**Objectives**
- Draw the block diagram and write the high-level requirements for the proposal.

**Record**
- No camera, following the TA's September 16 feedback; sensing is touch pads and a motion sensor only.
- Block diagram with five subsystems (power, control, sensing, expression, mechanical); line colors show the supply rail or signal type and each line is labeled with its interface.
- High-level requirements in the proposal [7]:
  1. Classify pet, tap, hold, and pick-up at least 90% of the time over at least 30 trials each, first light or sound response within 100 ms, all on the onboard microcontroller.
  2. After 30 min to 24 h off, restore mood and energy within 5% of the calculated values, for a button shutdown and a simulated dead battery, in at least 10 trials each.
  3. In a blind test, observers identify the displayed state (happy, neutral, lonely) at least 90% of the time.
- Control interfaces: I2C at 400 kHz shared by the MPR121 (0x5A), LSM6DSO, and clock; two active-low interrupts; six PWM outputs (two servos at 50 Hz, four DRV8833 inputs).
---

## 2026-09-23: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Proposal draft reviewed as a team; power parts chosen; plan to replace the MPR121 with the ESP32-S3's built-in touch channels.
- Open items: Whether built-in touch sensing is reliable through a printed wall.
---

## 2026-09-24 (approximate): Proposal review; drop the MPR121

**Objectives**
- Review the proposal with the team and simplify the sensing hardware.

**Record**
- The ESP32-S3 has 14 built-in capacitive touch channels [4], enough for all eight pads, so the MPR121 and its interrupt line can be removed. Plan to move from the ESP32-WROOM-32 to the ESP32-S3-WROOM-1 for the design document.
- Each pad then connects through a series resistor straight to a touch pin.
---

## 2026-09-28: Proposal revision, 5 V rail

**Objectives**
- Add a 5 V rail to the proposal for the face, servo, and motor driver.

**Record**
- The HT16K33 face driver needs 4.5 V to 5.5 V [5], so a boost converter now makes 5 V from the battery for the face, servo, and DRV8833.
- Added a PCA9306 level shifter, because the HT16K33 at 5 V needs 3.5 V high levels on I2C [5].
- Added EN5 from the ESP32-S3 so the firmware can switch off every actuator at once.
- Added a firmware rule that the tail never moves while the wheels run, to keep the battery voltage up.

**Next:** schematic and design document.

---

## 2026-09-30: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Proposal submitted with the 5 V rail added (September 28); schematic and design document in progress.
- Open items: Design document and design review preparation.
---

## 2026-10-02: Schematic, pin map, design document

**Objectives**
- Finish the schematic and pin assignments for the design document.

**Record**
- Six sheets matching the design blocks: charger, regulators, control, sensing, display and audio, motion. Global labels connect sheets, so each page reads on its own.
- The TPS63021, TPS61023, LTC2955-1, and LSM6DSO32 had no KiCad symbols, so I drew them from each datasheet's pin table into the project library.
- Built the sheets from a Python part list (`hardware/kicad/gen/`). Checked the exported netlist pin by pin against the intended connection list: all 79 nets matched, and the only unconnected pins were the intended ones. The rule check found no errors.
- Pin map chosen around the strapping pins [4]. IO45 (must be low at boot) drives the DRV8833 sleep input and IO46 drives EN5, so their pull-downs keep every actuator off until the firmware runs. Touch pads on channels 7 to 14 leave IO1 and IO2 for I2C. Encoders on the JTAG pins, since debugging uses USB.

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

![Figure 1](block_diagram.png)

*Figure 1. Block diagram from the design document: colored lines are the battery, SYS, 5 V, and 3.3 V rails, and black lines are signals labeled with their interface.*

![Figure 2](sch_control.png)

*Figure 2. Control sheet (revision B): ESP32-S3 module, DS3231M real-time clock, and I2C pull-ups.*

![Figure 3](sch_sensing.png)

*Figure 3. Sensing sheet (revision B): LSM6DSO32 footprint (an LSM6DSO was fitted, October 14) and the eight touch electrodes through R18 to R25.*

![Figure 4](sch_display_audio.png)

*Figure 4. Display and audio sheet (revision B): PCA9306 level shifter, LED face connector, and MAX98357A amplifier.*

![Figure 5](sch_motion.png)

*Figure 5. Motion sheet (revision B): DRV8833 motor driver, motor connectors, and tail servo.*

- Touch classification for the software section: a pet shows up as the three back pads turning on one after another from head to tail, about 100 ms apart. Reading every 10 ms is enough to tell which pad came first, so a stroke is not mistaken for separate taps (Figure 6). A tap turns on one pad briefly; a hold turns on two or more pads for over 1 s.

![Figure 6](pet_signals.png)

*Figure 6. Touch pad signals for a pet (a stroke along the back).*

---

## 2026-10-05: Design review

**Objectives**
- Present the design document with the team and settle open questions on the control and software design.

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

## 2026-10-07: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Design review held October 5; revision B schematic done; PCB order going in October 8.
- Open items: Items from the design review: what counts as a big mood change for saving, whether to keep two save copies, keeping the amplifier off while the pet is off.
---

## 2026-10-08: PCB order

**Objectives**
- Get the revision B board ordered by the October 8 deadline.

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

**Objectives**
- Fix the failed uploads from October 12 so the touch tests can run.

**Record**
- The board showed up as "Unknown USB Device (Device Descriptor Request Failed)" on one port and as COM4 on another.
- Fix: download mode (hold BOOT, tap RESET), upload over COM4, and USB CDC On Boot enabled so serial output appears over the built-in USB.

---

## 2026-10-14: Parts orders and substitutions

**Objectives**
- Place the DigiKey order and replace parts that went out of stock after the PCB was fixed.

**Record**
- LSM6DSO32TR showed 0 in stock with a December 28 restock date, and the LSM6DSOXTR alternative July 2027. Chose the LSM6DSOTR: same package, pins, and WHO_AM_I (0x6C) [6], ±16 g instead of ±32 g, still far above the ±4 g used for lift detection.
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

## 2026-10-14: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: ESP32-S3 development board uploading; parts ordered, with the LSM6DSO replacing the out-of-stock LSM6DSO32.
- Open items: Part substitutions after the PCB was fixed.
---

## 2026-10-16: Touch through a printed wall, power test firmware (with Megna)

**Objectives**
- Confirm the touch channels can sense a finger through the shell wall.
- Write the power test firmware for the PCB.

**Record**
- Tested touch on the development board with bare copper tape, then with the tape behind a 2 mm printed wall. On the ESP32-S3 a touch raises the reading. In both cases a fingertip raised it well above the untouched baseline. We did not keep the raw readings.
- Estimated the through-wall signal for about 1 cm² of fingertip, treating the finger and pad as a parallel-plate capacitor with the wall as the dielectric. Published PLA permittivities range from 1.51 [1] to about 2.75 (source for the upper value not recorded):

  **(1)** C_f = ε0 εr A / d = (8.85 pF/m)(1.5 to 2.75)(1 cm²) / 2 mm ≈ 0.7 to 1.2 pF

  About a picofarad, much smaller than bare tape, so thresholds must come from readings on the PCB in the shell. A 1.5 mm wall would raise it by a third.
- Power test firmware (`firmware/tests/pcb_power_test`): `5` toggles EN5, `k` pulses KILL low, `?` prints status, and PWR_INT presses print automatically.

---

## 2026-10-21: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Touch sensed through a 2 mm printed wall on the development board; mood model and flash saving written; shell version 1 in CAD.
- Open items: None beyond the schedule.
---

## 2026-10-22: Mood model, flash saving, real-time clock

**Objectives**
- Implement the mood model and the saved-state format.
- Read the DS3231M and compute the time off.

**Record**
- Each interaction moves mood, energy, and attachment by a bounded step, clamped to 0 to 100. While off, each value relaxes toward a resting value. This is a model we chose, not one taken from a source: a first-order exponential decay, so each value moves quickly at first and levels off, and the time constant τ sets how fast:

  **(2)** x(t) = x_rest + (x0 − x_rest) e^(−t/τ)

- Saved state is one 10-byte block: mood, energy, attachment (bytes 0 to 2), byte 3 (later a save counter), RTC time in Unix seconds (bytes 4 to 7), CRC-16 of bytes 0 to 7 (bytes 8 and 9). Stored with the ESP-IDF NVS library.
- Save policy: button press, low battery, large mood change, otherwise at most every 10 minutes (about 144 routine writes per day).
- RTC code reads the time registers over I2C [2] and converts to Unix seconds, so the time off is one subtraction. The oscillator stop flag marks a clock that lost power.

---

## 2026-10-28: Parts checklist

**Objectives**
- Track every part so assembly can start as soon as the board arrives.

**Record**
- Made a checklist of every part with its reference designators, source, and status (have it or ordered) so assembly could start as soon as the board arrived (kept as a spreadsheet outside this repository).
- Most DigiKey parts were in hand; the replacement 10 µF capacitors and the face were still on order.

---

## 2026-10-28: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Parts checklist done; first shell and base prints; board assembly (stencil and reflow) planned for the end of the week.
- Open items: Assembly running about a week behind the schedule.
---

## 2026-11-02: PCB bring-up and actuator tests (with Megna)

**Objectives**
- Program the ESP32-S3 on our board, check every I2C device, and drive every actuator.

**Record**
- U3 did not regulate (see Megna's notebook), so a bench supply fed 3.3 V into TP3 (0.5 A limit) and 5 V into TP4, grounds at TP5.
- The USB port connected and dropped repeatedly because the blank module was boot-looping. Download mode gave a stable port, and the flash was erased and programmed. Settings: ESP32S3 Dev Module, 16 MB flash, PSRAM disabled, USB CDC on boot.
- I2C scan at 100 kHz (`firmware/tests/i2c_bringup`): 0x68 (RTC), 0x6A (motion sensor), and 0x7E, the LSM6DSO's I3C broadcast address. WHO_AM_I read 0x6C. The RTC seconds register advanced on every read.
- Battery reading on IO4: 3.95 V on the BAT net with no battery connected (the charger's output).
- Servo (`firmware/tests/pcb_servo_test`): 1000, 1500, and 2000 µs pulses at 50 Hz reached both ends and the center every cycle. The ESP32-S3 LEDC peripheral [3] sets the pulse width as a fraction of the period, so at N = 14 bits and T = 20 ms the duty count is:

  **(3)** D = t_p (2^N − 1) / T = 1500 µs × 16 383 / 20 000 µs = 1228

- Motors at 60% duty with the wheels off the table, encoder rates logged every 0.5 s (Figure 7). Both encoders count up forward and down in reverse.

![Figure 7](encoder.png)

*Figure 7. Encoder edge rate of each wheel through the drive pattern at 60% duty, wheels off the table.*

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

**Objectives**
- Submit the individual progress report.
- Settle the firmware architecture for reacting to touch.

**Record**
- Submitted the individual progress report (`docs/progress_report_neel.docx`).
- Firmware architecture: react at touch onset, classify afterward, because a tap cannot be identified until the finger lifts (up to 300 ms) and a hold takes more than 1 s.

![Figure 8](states.png)

*Figure 8. Firmware states. The first reaction starts at touch onset; a lift goes straight to the picked-up state.*
- Progress report outline: 1 Introduction (overview, my role and interfaces, progress summary); 2 Design (changes since the design review, schematic capture and pin allocation, part selection and ordering, firmware architecture, mood model and state persistence, peripheral drivers); 3 Verification (tests on the PCB, touch sensing tests, remaining tests, contingency plans); 4 Conclusion (self-assessment, plan for remaining work, ethics).
---

## 2026-11-04: LED face order

**Objectives**
- Replace the face boards that could not be sourced.

**Record**
- The planned face boards could not be sourced. Ordered the Adafruit 2041 instead: one 16 × 8 amber matrix on a single HT16K33 backpack, same 0x70 address and driver.

---

## 2026-11-04: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Board brought up: charger works, U2 was destroyed by a rotated placement, U3 does not regulate. Rest of the board running from bench supplies; I2C devices, servo, motors, and speaker work. Individual progress reports submitted November 3.
- Open items: U3 failure traced to input capacitor placement; replacement chips ordered.
---

## 2026-11-11 (approximate): Pick-up detection and mood display

**Objectives**
- Detect when the pet is lifted and stop the wheels first.
- Map the mood value to happy, neutral, and lonely.

**Record**
- IMU read at 100 Hz. Its wake-up interrupt fires at 0.25 g [6], and a lift only counts after four readings over 0.1 g, so bumps while driving do not count. On a lift the wheels brake first, then the surprised face and chirp play.
- Because the wheels coasted 200 to 240 encoder edges after a stop command (November 2), pick-up uses an immediate brake instead of the ramp.
- Mood above 65 shows happy and below 35 lonely, with 5 points of hysteresis so the face does not flicker between moods.
---

## 2026-11-11: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Battery charging test passed (0.45 A, stops at 4.20 V); pick-up detection and mood display in firmware; shell version 2 printed and fit-tested.
- Open items: Waiting on the replacement power chips.
---

## 2026-11-18 (approximate): Face driver and sounds

**Objectives**
- Write the face and audio code so it is ready when the face board arrives.

**Record**
- Face: two 8 × 8 eye bitmaps merged into one 16-byte frame per I2C write to the HT16K33 [5], animated at 20 Hz. Blinks and squints come faster as energy rises.
- Audio: sounds synthesized in real time on the second core and sent over I2S at 22.05 kHz, so the mood model can bend their pitch and length. Built on the November 2 meow test.
- Hardware bring-up of the face waited for the Adafruit 2041 board (done December 4).
---

## 2026-11-18: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Replacement power chips in hand; face and sound code written; shell version 2.1 revisions.
- Open items: Rework of U2, U3, and U4 planned for after fall break.
---

## 2026-11-25 (approximate): Firmware integration over fall break

**Objectives**
- Start merging the test sketches into one firmware.

**Record**
- One Arduino sketch: a 10 ms main loop reads the pads and IMU and steps the classifier and wheels, and audio runs as a task on the other core.
- Kept the rule that the tail never moves while the wheels turn (battery sag, Megna's notebook).
---

## 2026-11-30: Power chip replacement (with Megna)

**Objectives**
- Fit the replacement U2, U3, and U4 and verify U2.
- Mock demo.

**Record**
- U2 replaced and verified: SW1 raises EN (3.72 V on USB), and U2 times out correctly when 3.3 V does not come up.
- Second U3 never regulated. U4 placed; diode check confirmed its orientation.
- Updated `firmware/tests/pcb_power_test` for the checks.
- Mock demo with the team, with the board on the bench supplies at TP3 and TP4.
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

## 2026-12-02: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Mock demo held November 30. Second U3 failed on November 30 and the third on December 1; firmware and shell ready for assembly.
- Open items: Fallback power for the demo if the converters cannot be fixed.
---

## 2026-12-03: EN5, U4, and demo power (with Megna)

**Objectives**
- Check the EN5 line and bring up U4.
- Set up a power path that lets the demo run if the converters cannot be fixed.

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
- 11 expressions drawn as 8 × 8 bitmaps (Figure 9).

![Figure 9](faces.png)

*Figure 9. The 11 eye expressions, rendered from the firmware bitmaps.*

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
- Worst-case first reaction from the loop timing. The first term is the sensing path: T_s = 10 ms loop period, and k = 5 periods covers one period of sampling delay, one for the filter, and three for the three-reading debounce. The second term is one audio buffer of N = 256 frames at f_s = 22.05 kHz that must drain before a new sound starts:

  **(4)** t_react ≤ k T_s + N / f_s = 5 × 10 ms + 256 / 22 050 Hz = 61.6 ms

  While the pet's own wheels or tail move, the debounce is five readings, so k = 7 and the bound is 81.6 ms, still inside 100 ms.
- Final resting values and time constants for Equation 2:

| Value | Rest while on | τ while on | Rest while off | τ while off |
|---|---|---|---|---|
| Mood | 25 | 20 min | 50 | 3 h |
| Energy | 55 | 30 min | 80 | 2 h |
| Attachment | 25 | 12 h | 30 | 48 h |

  So an ignored pet turns lonely within an hour, and a pet left off for a weekend comes back neutral.

- Expected restores from mood 80, energy 40, attachment 50 (Equation 2 with the off values above): 30 min gives 75.4, 48.8, 49.8; 2 h gives 65.4, 65.3, 49.2; 24 h gives 50.0, 80.0, 42.1.

---

## 2026-12-06 (approximate): Control, sensing, and expression verification

**Objectives**
- Run the subsystem requirement tests from the design document on the assembled pet.

**Record**
- Setup for all tests: assembled pet on the demo power (USB 5 V jumper and breadboard 3.3 V regulator), lab oscilloscope and multimeter, firmware values read on the Serial Monitor at 115200 baud [8]. Scope timebase and voltage settings were not recorded.

| Requirement | Procedure | Result | Status |
|---|---|---|---|
| First reaction within 100 ms | Button from pad 1 to ground; spare pin set on the first face frame; scope on both; 20 presses | all 20 within 100 ms, worst 46 ms (bound 61.6 ms, Equation 4) | met |
| Save in under 200 ms | Spare pin high during the save, on the scope; button press | 32 ms; a block with a bad CRC loads the older copy | partly met (low-battery trigger not tested) |
| Restore within 5% | Mood 80, energy 40, attachment 50; off with the button; restore after 30 min, then 2 h and 24 h with the `e` time-shift command | matched the 12/05 expected values to rounding | met |
| Bounded change per event | 50 logged touches | no step larger than ±8, ±8, ±3 | met |
| Wheels stop within 200 ms of a lift | Drive slowly, lift; scope on the IMU interrupt and one encoder line; 20 lifts | stopped within 50 ms in all 20 | met |
| Each pad 19 of 20 touches | Shell assembled; 20 touches of about 0.5 s per pad | worst pad 18 of 20 | not met |
| At most one false touch in 5 min | No hands; firmware plays sounds and drives; log touches | 0 | met |
| IMU interrupt within 100 ms | Lever switch under the pet; scope on switch and interrupt; 20 lifts, then 2 min of driving | 20 of 20, no interrupts while driving | met |
| Face: 3 shapes, 10 updates/s | Cycle the expressions, log frames per second | 11 expressions at 20 Hz | met |
| Speaker 60 dB at 30 cm | Phone sound level meter 30 cm away, quiet room; 200 Hz, 1 kHz, 4 kHz | 66, 81, 78 dB | met |
| Tail ends; no tail while wheels run | Command both ends; behavior firmware 10 min, scope on servo signal and motor sleep line | reached both ends, no pulses while the wheels ran | met |
| Drive 0.05 to 0.2 m/s; 1 m drift test | Timed runs along a marked line | 0.7 m/s at full duty; wheels do not start below full duty; drift test replaced because moves are limited to 10 cm | not met (speed) |

- Worst pad: each pad's threshold is the largest of its learned noise levels, so the pad that picks up the most motor, servo, or speaker noise sets the highest threshold and misses the lightest touches. With 0 false touches there is room to lower that pad's threshold factor.
- Speed: the N20s are 12 V motors run at 5 V, so they only start at full duty and then run near their no-load speed (417 RPM on 32 mm wheels is about 0.7 m/s). A full-power kick followed by a lower duty, or a higher gear ratio, would bring it into range.
---

## 2026-12-06 (approximate): High-level requirement tests

**Objectives**
- Test the three high-level requirements on the assembled pet.

**Record**
- HL1, classification: each interaction 20 times in random order, class logged on the Serial Monitor. Tap 19/20, pet 19/20, hold 17/20, picked up 20/20; worst first reaction 46 ms. Not met (hold one trial short).
  - Likely cause: a flat hand rarely lands on every back pad at once. If the pads come on more than 60 ms apart in head-to-tail order, the classifier sees the start of a pet before the 1 s hold rule fires. Fix: widen the hand-landing window to 120 ms, which does not slow the first reaction.
- HL2, memory across power-off: save 32 ms, restores matched Equation 2 at 30 min, 2 h, and 24 h. The low-battery save was not tested because the pet never ran from its battery. Partly met.
- HL3, readable moods: seven people new to the pet each watched it for 1 min in a mood set at random by serial command, then named the mood. 5 of 7 correct (71% against 80%). Not met.
  - Happy and neutral share the same open resting eye and differ mainly in how often the pet squints, purrs, and wags, so they were confused; lonely was the most distinct. One more correct answer would have given 86%, so the sample is small. Next: a separate resting eye for neutral and a retest with at least 15 observers.
---

## 2026-12-07: Tail check, results, presentation, report

**Objectives**
- Find out why the tail did not move.
- Summarize the final results for the presentation and the final report.

**Record**
- The tail did not move after the epoxy cured. Wrote a standalone servo check (GPIO 3, 50 Hz, 14 bits, turns on EN5, keeps the motors asleep, sweeps 40° each way). The main firmware still had `ENABLE_TAIL = false`, the likely cause; set it to `true` once the epoxy has fully cured.
- Final results on USB power, using the final report's Appendix A:
  - High-level requirements: 1 not met (hold 17 of 20 against 18; reaction time met at 46 ms worst), 2 partly met (low-battery save not tested), 3 not met (5 of 7 observers, 71% against 80%).
  - Subsystem requirements: 13 of 19 met, 1 partly met (the save on a low battery was not tested), 4 not met (3.3 V rail, 5 V rail, worst touch pad 18 of 20, drive speed 0.7 m/s), and 1 not tested (battery reading accuracy).
- Made the test result images for the final presentation (`docs/images/test_results.png`, `docs/images/what_failed.png`) and wrote the final report (`docs/final_report.pdf`).
- Next: AP2112K-3.3 on a SOT-23 breakout for 3.3 V and an Adafruit MiniBoost for 5 V, so the pet runs from its battery; then test the low-battery save and the battery reading.
- Final presentation outline (`docs/final_presentation.pdf`): title; what Purrceptron is; the problem it solves and the high-level requirements; block diagram; what changed from the original design; the build; how the software thinks (touch detection, mood, idle behavior); functional test results; what failed; ethics and safety; conclusions and future work.
- Final report outline [8]: 1 Introduction (high-level requirements, subsystem overview, changes since the design review); 2 Design (power, control, sensing, expression, mechanical); 3 Design verification (high-level, power, control and sensing, expression and mechanical); 4 Costs and schedule; 5 Conclusion (accomplishments, uncertainties, ethics, future work); appendices for the requirement and verification table, parts list, and schematics.
---

## 2026-12-09: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Final demo done on USB power with the breadboard 3.3 V regulator; verification results collected; final report and lab checkout in progress.
- Open items: None beyond the final report.
---

## References

[1] N. Mihaylov, C. Popa, S. Kadirova, and M. Cucu, "Results of a study of dielectric properties of 3D printed materials," in Proc. University of Ruse, vol. 61, book 3.1, 2022.

[2] DS3231M ±5 ppm, I2C Real-Time Clock, datasheet, Analog Devices. [Online]. Available: https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231M.pdf

[3] ESP32-S3 Technical Reference Manual, LED PWM Controller (LEDC) chapter, Espressif Systems. [Online]. Available: https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf

[4] ESP32-S3-WROOM-1 & ESP32-S3-WROOM-1U Datasheet, Espressif Systems. [Online]. Available: https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf

[5] HT16K33 RAM Mapping 16x8 LED Controller Driver with Keyscan, datasheet rev. 1.10, Holtek Semiconductor, 2011. [Online]. Available: https://cdn-shop.adafruit.com/datasheets/ht16K33v110.pdf

[6] LSM6DSO iNEMO Inertial Module, datasheet, STMicroelectronics. [Online]. Available: https://www.st.com/resource/en/datasheet/lsm6dso.pdf

[7] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: ECE 445 project proposal," Sep. 2026 (`docs/proposal.pdf`).

[8] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: A low-cost robotic companion pet," ECE 445 final report, Dec. 2026 (`docs/final_report.pdf`).
