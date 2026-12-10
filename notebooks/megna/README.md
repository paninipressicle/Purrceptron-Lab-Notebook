# Megna Naidu: Lab Notebook

**Purrceptron, ECE 445 Fall 2026, Team 34**
Role: power circuit design and component values, PCB assembly, power bring-up and testing with Neel.

Compiled December 7, 2026 from the team's dated records: chat history, file dates, the design document, the progress report, and the bring-up log. Entries marked (approximate) were dated from the weekly schedules in the progress reports and the final report: the work happened in that week, but the exact day was not recorded. Test results are the ones reported in the final report (`docs/final_report.pdf`, Appendix A); instrument settings that were not written down at the time are marked as not recorded. Weekly TA check-ins with Denghan Xiong were on Wednesdays: we met in person when we had open questions or a detail to discuss, and otherwise sent our progress by email. Each check-in entry lists the progress we reported and the open items that week; which weeks were in person and the TA's replies were not written down at the time, except where an entry notes his feedback.

**AI use:** I used an AI assistant to help compare and pick parts, find the relevant sections of datasheets, check my equations and calculations, and work through debugging during power bring-up. I checked every value against the datasheets and my own measurements, and the final design decisions are my own.
---

## 2026-09-03 (approximate): Project idea and request for approval

**Objectives**
- Agree on a project idea with Neel and Vinny and submit the request for approval.

**Record**
- Idea: a hand-sized robot pet for people who cannot keep a real one (housing rules, allergies, cost, travel, daily care). It should react to how it is touched and remember how it has been treated, unlike virtual pets that only live on a screen or robot pets that repeat scripted behaviors.
- Background reading for the problem statement: the U.S. Surgeon General's advisory on loneliness [10] and the PARO robotic seal study [11], which showed that a touch-responsive robot helps but is too expensive for one owner.
- My area: the power subsystem.

**Next:** decide how the pet is powered and charged.
---

## 2026-09-10 (approximate): Power source, charger, and battery choice; team contract

**Objectives**
- Decide how the pet gets its power.
- Sign the team contract.

**Record**
- Decision with the team: the pet should run from USB or from its own battery, and the battery should charge whenever USB is plugged in. That needs a USB input, a rechargeable cell, and a charger that can power the pet and charge the cell at the same time.
- USB-C receptacle (GCT USB4105). A USB-C source only turns on 5 V when it sees a pull-down on CC, so CC1 and CC2 each get a 5.1 kΩ resistor to ground [8].
- Charger: BQ24074 [1]. Chosen because:
  - its power path feeds the system (SYS) from USB while it charges the battery, so the pet runs while charging
  - it has a battery temperature (TS) input, a safety timer, and a programmable charge current
  - USB500 mode limits the input to 500 mA, so any laptop port or phone charger works
- Battery: one 3.7 V lithium polymer cell, Adafruit 2500 mAh [6]. It has its own protection circuit (over-charge, over-discharge at about 2.8 V, short circuit), so we do not build a pack ourselves. Flat (60 × 50 × 7.3 mm), so it can sit under the PCB.
- Battery safety plan from the course guidelines [9]: never charge unattended, charge in a fire-safe bag, stop using any cell that swells or gets hot.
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

## 2026-09-17 (approximate): Proposal: power subsystem

**Objectives**
- Write the power subsystem section and its requirements for the proposal.

**Record**
- Camera dropped after the TA's September 16 feedback, so the power budget covers only the touch pads, motion sensor, face, speaker, tail, and motors.
- The cell runs from 4.2 V (full) to about 3.0 V (empty), which crosses the 3.3 V logic rail, so a linear regulator would drop out partway through the discharge. Chose a buck-boost converter (TPS63020) for 3.3 V, which regulates for inputs above and below its output [2].
- Soft power: a pushbutton and latch control the 3.3 V converter's enable, so the microcontroller can save its state before it turns itself off.
- Battery monitor: 1% resistor divider with ratio 0.5, so 3.0 V to 4.2 V maps to 1.5 V to 2.1 V on one ADC pin.
- Requirements written for the proposal: 3.3 V ± 0.1 V, a low-battery save triggered at a 3.50 V reading, and the divider ratio and tolerance above.
---

## 2026-09-23: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Proposal draft reviewed as a team; power parts chosen; plan to replace the MPR121 with the ESP32-S3's built-in touch channels.
- Open items: Whether built-in touch sensing is reliable through a printed wall.
---

## 2026-09-24 (approximate): Proposal review and power parts

**Objectives**
- Review the proposal draft with the team and pick the power parts.

**Record**
- Proposal review with the team. The HT16K33 face driver and the servos need about 5 V, which the 3.3 V rail cannot supply, so the proposal needs a 5 V rail (added on September 28; see Neel's notebook).
- Power parts for the proposal: BQ24074 charger, TPS63020 3.3 V buck-boost, TPS61022 5 V boost from the battery, a soft power latch, and the 0.5 battery divider.
- Main ideas of the submitted proposal (`docs/proposal.pdf`) [12]:
  - Five subsystems: power, control (ESP32-WROOM-32 and a DS3232 real-time clock), sensing (eight copper electrodes on an MPR121 touch controller, LSM6DSO motion sensor), expression (LED matrix on an HT16K33, amplifier and 1 W speaker, head and tail servos, two gearmotors on a DRV8833), and mechanical (printed shell and drive chassis).
  - High-level requirements: classify a pet, tap, hold, and pick-up at least 90% of the time over 30 trials each with a first reaction within 100 ms; restore mood and energy within 5% after 30 min to 24 h off, for a button shutdown and a simulated dead battery; observers identify the mood at least 90% of the time.
  - Power requirements: 5 V ± 0.25 V and 3.3 V ± 0.1 V, 5 V ripple under 100 mV peak to peak at 0.75 A, low-battery save at a 3.50 V reading.
---

## 2026-09-30: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Proposal submitted with the 5 V rail added (September 28); schematic and design document in progress.
- Open items: Design document and design review preparation.
---

## 2026-10-02: Power circuit values and battery sag analysis

**Objectives**
- Set the component values for the charger, both converters, the power controller, and the battery monitor.
- Check the battery voltage margin under the worst-case load for the design document.

**Record**
- Charger (BQ24074): USB500 mode (EN2 low, EN1 high), so any laptop port can charge the pet. ISET sets the programmed ceiling:

  **(1)** I_CHG = K_ISET / R_ISET = 890 AΩ / 1.0 kΩ = 0.89 A  (K_ISET from the BQ24074 datasheet [1])

  The 500 mA input limit sets the real current, about 0.45 A, so an empty 2500 mAh cell needs about 5.6 h in constant current. R32 = 68 kΩ sets the timers:

  **(2)** t_PRECHG = 48 s/kΩ × 68 kΩ ≈ 54 min, t_MAXCHG = 10 × t_PRECHG ≈ 9.1 h  (timer constants from the BQ24074 datasheet [1])

  Charging ends at about 89 mA (10% of the programmed current) with the cell at 4.20 V. RT1 (10 kΩ NTC) pauses charging outside the temperature window.
- 3.3 V (TPS63021): fixed-output version, no feedback divider. It holds 3.3 V for any input from 1.8 V to 5.5 V [2], which covers the cell's 4.2 V to 3.0 V range; a linear regulator would drop out once the cell nears 3.3 V. PS/SYNC tied to SYS for fixed-frequency switching, so ripple stays predictable for touch sensing. L1 = 1.5 µH, two 10 µF in, 22 µF out.
- 5 V (TPS61023) from BAT:

  **(3)** V_OUT = V_FB × (1 + R9 / R10) = 0.595 V × (1 + 732 kΩ / 100 kΩ) = 4.95 V  (feedback equation and V_FB from the TPS61023 datasheet [3])

  Worst case with the reference at 580 mV to 610 mV and 1% resistors: 4.74 V to 5.17 V, inside 4.70 V to 5.20 V. EN5 has a 100 kΩ pull-down; with EN low the output disconnects from the battery.
- Power controller (LTC2955-1) timing, from the LTC2955 datasheet [4]:

| Event | Time |
|---|---|
| Button held before turn-on | 32 ms |
| Window for KILL to go high after turn-on | 512 ms (304 ms to 720 ms) |
| KILL low to EN released | 60 µs maximum |
| Lockout after EN released | about 1 s |
| Button held to force power off | about 5.3 s (C5 = 1 µF) |

- Battery monitor: 1 MΩ / 1 MΩ divider, 0.5 × BAT, 2.1 µA at 4.2 V.
- Sag analysis: worst case is driving with the face on and a sound playing at the 3.60 V save trigger. The 5 V rail carries the face (0.15 A) and both motors starting (0.375 A each, scaled from the 0.45 A stall current at 6 V [5]), 0.9 A total. Assuming 90% efficient converters and the speaker at 1 W and 85%:

  **(4)** P = (5 V × 0.9 A) / 0.9 + 1 W / 0.85 + (3.3 V × 0.11 A) / 0.9 = 5.00 + 1.18 + 0.40 = 6.58 W

  With a −4% reading error the cell may be at V_cell = 3.60 V / 1.04 = 3.46 V. Derivation of the terminal voltage: the converters draw constant power, so the current is I = P / V_T, and the source resistance R (cell, protection circuit, wiring; estimated 0.25 Ω) drops I·R:

  V_T = V_cell − (P / V_T) R  →  V_T² − V_cell V_T + PR = 0

  Taking the larger root of the quadratic:

  **(5)** V_T = (V_cell + √(V_cell² − 4PR)) / 2 = (3.46 + √(3.46² − 4 × 6.58 × 0.25)) / 2 = 2.89 V

  That is 0.09 V above the 2.8 V protection cutoff of the cell [6]. Setting V_T = 2.8 V in the quadratic and solving for R gives the margin:

  **(6)** R_max = V_T,min (V_cell − V_T,min) / P = 2.8 × (3.46 − 2.8) / 6.58 = 0.28 Ω

  Moving the tail at the same time adds 5 V × 0.3 A / 0.9 = 1.67 W, so P = 8.25 W and Equation 5 gives V_T = 2.69 V, below the cutoff. So the tail never moves while the wheels run.

![Figure 1](sch_charger.png)

*Figure 1. Charger, USB-C input, status LEDs, and battery divider.*

![Figure 2](sch_regulators.png)

*Figure 2. LTC2955 (U2), TPS63021 (U3), and TPS61023 (U4).*
- Changes from the proposal for the design document:
  - 3.3 V part changed from the adjustable TPS63020 to the fixed-output TPS63021, so no feedback resistors are needed.
  - 5 V part changed to the TPS61023, which fully disconnects its output from the battery when EN5 is low [3].
  - The soft power latch became an LTC2955 pushbutton controller, so a press only asks the firmware to save (PWR_INT) and power goes off when the firmware pulls PWR_KILL low [4].
  - Low-battery save moved from 3.50 V to 3.60 V to leave margin for the sag in Equation 5.
- Design document outline (`docs/design_document.pdf`) [13]: 1 Introduction (problem, solution, visual aid, high-level requirements); 2 Design (physical design, block diagram, subsystem requirements and verification tables, hardware design, software design, part selection, tolerance analysis, cost, schedule, risk analysis); 3 Ethics and safety. My parts: the power subsystem table (2.3.1), hardware design (2.4), battery choice (2.6.3), and the tolerance analysis (2.7).
---

## 2026-10-05: Design review

**Objectives**
- Present the design document with the team and collect feedback on the power design.

**Record**
- Design review with the team.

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
- Get the board ordered by the October 8 deadline.

**Record**
- PCB ordered with the team.

---

## 2026-10-14: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: ESP32-S3 development board uploading; parts ordered, with the LSM6DSO replacing the out-of-stock LSM6DSO32.
- Open items: Part substitutions after the PCB was fixed.
---

## 2026-10-16: Power test firmware and touch tests (with Neel)

**Objectives**
- Write firmware to exercise EN5, KILL, and the battery reading once the PCB arrives.
- Check that a fingertip can be sensed through the planned shell wall.

**Record**
- Power test firmware with Neel (`firmware/tests/pcb_power_test`) for EN5, KILL, and the battery reading.
- Touch tests on an ESP32-S3 development board, bare tape and then behind a 2 mm printed wall. A fingertip raised the reading well above baseline in both cases.

---

## 2026-10-21: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Touch sensed through a 2 mm printed wall on the development board; mood model and flash saving written; shell version 1 in CAD.
- Open items: None beyond the schedule.
---

## 2026-10-28: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Parts checklist done; first shell and base prints; board assembly (stencil and reflow) planned for the end of the week.
- Open items: Assembly running about a week behind the schedule.
---

## 2026-10-30: Stencil, placement, and reflow

**Objectives**
- Assemble the first board.

**Record**
- Stencil printed, parts placed, reflowed, then through-hole parts hand soldered. Finished about one week later than the schedule.
- Orientation checks before power: U8 (PCA9306) and a tantalum capacitor were placed rotated and corrected before they could cause damage.

---

## 2026-11-01: Power bring-up, charger and U2 (with Neel)

**Objectives**
- Verify the charger and the power path, then bring up U2.

**Record**
- Charger works: green PG LED lights on USB, SYS reads 4.3 V to 4.5 V. With the bench on TP1, SYS is 3.7 V.
- U2 (LTC2955) was placed rotated 180°, since the package fits the footprint either way. It put 4.5 V on its 2.7 V timer pin and was destroyed. Temporary fix: U2 removed and pads 6 (SYS) and 7 (EN_3V3) bridged so U3 stays enabled.
- Test setup for all bring-up tests with Neel: lab multimeter and bench supply, every voltage measured against TP5 (GND) [14].
- USB input and power path: USB-C from a laptop, no battery attached, meter on TP2 (SYS). Green LED on; SYS 4.5 V with no load and 4.3 V with the board running. The first USB-C cable gave no output and was swapped.
- Charger path unpowered, diode mode between TP1 (BAT) and TP2 (SYS): 0.83 V with the red lead on TP1 and 0.55 V with it on TP2. The continuity beeper sounds because of the charger's internal FET body diode, not a short.
- Power controller turn-on: pressed SW1 while measuring U2 pins 5 (PB), 6 (VIN), and 7 (EN). PB fell to 0 V and VIN read 4.5 V, but EN never rose, which led to finding the rotated U2 above.
---

## 2026-11-02: U3 failure analysis (with Neel)

**Objectives**
- Find out why the 3.3 V rail does not come up.

**Record**
- U3 (TPS63021, first chip) did not regulate: EN 4.3 V, both VIN pins 4.3 V, ground and exposed pad confirmed in diode mode, but the switch node sat at 0.00 V to 0.01 V and the output at 0.3 V to 0.4 V with only 10 mA load.
- Probing U3, multimeter against TP5, EN tied to SYS:

| Measurement | Expected if U3 works | Measured | What it rules out |
|---|---|---|---|
| EN, pin 12 | above 1.2 V | 4.3 V | missing enable |
| VINA pin 1 and VIN pin 10 | 4.3 V to 4.5 V | 4.3 V | missing supply |
| GND, pin 2 | 0 V | 0 V | open control ground |
| Diode mode, TP5 to switch pin 8 | 0.3 V to 0.7 V | in range | unsoldered center pad |
| Diode mode, switch pin 8 to TP2 | 0.3 V to 0.7 V | in range | unsoldered VIN pins |
| Package marking | PS63021 | PS63021 | wrong part |
| Bench 3.3 V into TP3 | tens of mA | 0.01 A at 3.2 V | short on the rail |
| Switch node, DC | about 3.3 V | 0.00 V to 0.01 V | chip running |
| Output at C9 | 3.3 V | 0.3 V to 0.4 V | none: this is the failure |

- 3.3 V rail loads: unpowered, diode mode TP3 to TP5 read a steady 2.0 V to 2.5 V (no reversed part, no short). Powered from the bench at 3.30 V with a 0.3 A limit into TP3, the rail held 3.2 V at 0.01 A and nothing got warm, so the ESP32-S3, motion sensor, and clock are healthy.
- 5 V rail loads: bench at 5.0 V into TP4, current limit raised from 1 A to 2.5 A for the motors. Tail servo, both motors, and the motor driver ran.
- Cause found in the layout: C6 and C7 ended up in the column of SYS capacitors beside the charger, 43 mm from U3, while TI calls for 10 µF as close as possible to VIN and PGND [2], [7]. With about 40 nH of loop inductance, a 2 A step in 10 ns gives L di/dt = 8 V, which on top of 4.3 V exceeds the 7 V absolute maximum on VIN.
- The schematic note said to place C6, C9 to C11, and L1 tight to U3; the placement was not checked before the order.
- Rest of the board brought up from bench supplies: 3.3 V into TP3, 5 V into TP4, grounds at TP5. Neel's actuator tests ran on this setup the same day.

![Figure 3](u3_layout.png)

*Figure 3. Layout around U3. The nearest 10 µF input capacitors are about 43 mm away, and the exposed pad has no ground vias.*

![Figure 4](u3_pinout.png)

*Figure 4. U3 (DFN-14) pin map used for probing.*

---

## 2026-11-03: Progress report and replacement parts

**Objectives**
- Submit the individual progress report.
- Order replacement power chips and plan the rework.

**Record**
- Submitted the individual progress report (`docs/progress_report_megna.docx`).
- Replacement U2, U3, and U4 ordered from Mouser. Planned rework: a 10 µF capacitor from the SYS via beside U3 to the ground pad of C9, and a ceramic capacitor at the U4 output.
- Progress report outline: 1 Introduction (overview, my role and interfaces, progress summary); 2 Design (changes since the design review, charger and battery monitor, regulators and power controller, battery sag margin, PCB assembly); 3 Verification (tests performed, failure analysis of U2 and U3, remaining tests, contingency plans); 4 Conclusion (self-assessment, plan for remaining work, ethics).
- Proposed tests for the remaining power requirements, from the progress report [14]:

| Test | Procedure | Pass criterion |
|---|---|---|
| Battery charging | Cell at about 3.7 V in a fire-safe bag, multimeter in series with the battery lead; record current, voltage, and red LED every 15 min until the LED turns off; never unattended | 0.35 A to 0.5 A while charging; stops at 4.20 V ± 0.05 V with no current |
| Battery reading accuracy | Same session: firmware reading vs. multimeter on BAT every 15 min | within ±4% at every point |
| 3.3 V regulation | Bench supply on the battery connector at 3.0, 3.7, 4.2 V; 11 Ω on TP3; meter and scope | 3.2 V to 3.4 V, ripple recorded |
| Button and KILL | Scope on PWR_INT, PWR_KILL, TP3; firmware waits 2 s before KILL; then hold the button | rail stays on for 2 s, off within 50 ms of KILL; forced off after about 5.3 s |
| 5 V regulation and EN5 | 5.6 Ω on TP4 at 3.0, 3.7, 4.2 V; then EN5 low | 4.70 V to 5.20 V; below 0.1 V with EN5 low |
| Battery source resistance | BAT at rest and 100 ms after stepping the 5 V load from 0 to 0.88 A; R = ΔV / (5 × 0.88 / (0.9 × V_BAT)) | 0.28 Ω or less, otherwise raise the save threshold |
| Battery life | Run the demo firmware on battery, log the reading every minute until the save threshold | at least 3 h of intermittent use |

- Contingency if U3 fails again: feed TP3 from a 3.3 V low-dropout regulator board wired from SYS.
---

## 2026-11-04: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Board brought up: charger works, U2 was destroyed by a rotated placement, U3 does not regulate. Rest of the board running from bench supplies; I2C devices, servo, motors, and speaker work. Individual progress reports submitted November 3.
- Open items: U3 failure traced to input capacitor placement; replacement chips ordered.
---

## 2026-11-10 (approximate): Supervised battery charging test

**Objectives**
- Verify that the battery charges from USB-C and stops on its own when full (power requirement P4).

**Record**
- Setup: cell at about 3.7 V inside a fire-safe bag, USB-C from a laptop, multimeter in series with the battery lead. Stayed with the pet for the whole charge.
- Red charging LED turned on when USB was plugged in.
- Charge current: 0.45 A, inside the 0.35 A to 0.5 A requirement and matching the 500 mA USB limit (Equation 1 sets a higher 0.89 A ceiling, so the USB limit is what sets the current).
- The red LED turned off with the cell at 4.20 V, and the meter showed no current into the cell. P4 met.
- The battery reading comparison planned for the same session was not run. P5 (reading within ±4%) stays untested; the reading path itself works (3.95 V on BAT on November 2).
- Meter range and the 15-minute readings during the charge were not recorded.
---

## 2026-11-11: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Battery charging test passed (0.45 A, stops at 4.20 V); pick-up detection and mood display in firmware; shell version 2 printed and fit-tested.
- Open items: Waiting on the replacement power chips.
---

## 2026-11-13 (approximate): Rework preparation

**Objectives**
- Plan the U2, U3, and U4 rework so it can be done as soon as the replacement chips arrive.

**Record**
- Rework list for U3: a 10 µF 0805 capacitor from the SYS via beside pin 13 to the ground pad of C9, extra solder on pins 10 and 11, and a 100 kΩ pull-up from SYS to EN in case leakage holds EN low.
- U4: add a ceramic capacitor at its output; the nearest 5 V capacitor (C26) is about 18 mm away and a boost converter's output current is pulsed [7].
- First power-up of each new chip on a bench supply on the battery connector with a 0.5 A limit.
---

## 2026-11-18 (approximate): Replacement chips and subsystem tests on bench power (with Neel)

**Objectives**
- Check the replacement power chips.
- Keep testing the other subsystems on bench power while the rails are down.

**Record**
- Replacement LTC2955, TPS63021, and TPS61023 from Mouser in hand.
- Continued subsystem tests with Neel on the November 2 bench setup (3.3 V into TP3, 5 V into TP4): I2C devices, motion sensor, clock, servo, motors, and speaker all responding.
- Rework scheduled for after fall break (November 23 to 29).
---

## 2026-11-18: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Replacement power chips in hand; face and sound code written; shell version 2.1 revisions.
- Open items: Rework of U2, U3, and U4 planned for after fall break.
---

## 2026-11-30: U2, U3, and U4 rework (with Neel)

**Objectives**
- Replace U2 and U3, place U4, and get both rails running from the board.
- Mock demo.

**Record**
- U2 replaced and verified: SW1 raises EN (3.72 V on USB), and U2 times out correctly when 3.3 V does not come up.
- Second U3 never regulated.
- U4 placed; diode check confirmed orientation (R10 left pad to TP5 reads OL).
- Mock demo with the team. The board ran from the bench supplies at TP3 and TP4, since neither converter was working yet.
---

## 2026-12-01: Third U3 (with Neel)

**Objectives**
- Fit a third U3 and find out whether the chip or its layout is at fault.

**Record**
- Removed the second U3; pin 14's pad (PG, unused) came off with it.
- Third U3 soldered just after midnight. It switches but cannot hold the rail: with nothing on TP3, tapping SW1 makes TP3 jump and fall to 0 V within about 0.5 s, after which U2 turns EN off because KILL never rises. With the bench at 3.00 V on TP3, tapping SW1 lifts TP3 to 3.15 V.
- Layout findings (compared against TI's switching-supply layout guidelines [7]): every SYS capacitor is about 5 cm from U3, reached through 7 cm to 9 cm of 0.2 mm trace and about nine vias; VINA has no local 0.1 µF; U3's exposed pad has no vias (11.5 mm of 0.2 mm trace to the ground plane).

![Figure 5](u2_en_location.png)

*Figure 5. U2 EN location used when probing the enable line.*

---

## 2026-12-02: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Mock demo held November 30. Second U3 failed on November 30 and the third on December 1; firmware and shell ready for assembly.
- Open items: Fallback power for the demo if the converters cannot be fixed.
---

## 2026-12-03: U4 failures and the demo power bypass (with Neel)

**Objectives**
- Bring up U4 for the 5 V rail.
- If the converters cannot be fixed in time, set up a power path that lets the demo run.

**Record**
- The first U4 under power put out 5.6 V instead of 4.95 V (13% high) and then overheated; the second also failed. An output above the setpoint points to the feedback path, most likely the FB solder joint. U4's output capacitors are 34 mm to 37 mm away and its input capacitor about 56 mm away.
- Demo power: a jumper feeds USB VBUS to the 5 V rail, and a linear regulator on a breadboard makes 3.3 V from USB. The LTC2955 soft power latch still handles power-off.

![Figure 6](demo_wiring.png)

*Figure 6. Demonstration wiring: the breadboard 3.3 V linear regulator (red breadboard) and the USB-to-5 V jumper, with the shell open.*
---

## 2026-12-04 (approximate): Power verification on the demo setup (with Neel)

**Objectives**
- Run the power tests that can be done on USB power with the demo wiring.

**Record**
- P1, 3.3 V rail: U3 never held the rail, so the requirement over the 3.0 V to 4.2 V battery range could not be tested. With the breadboard regulator on USB and an 11 Ω load (about 300 mA) on TP3, the multimeter read 3.28 V, inside 3.3 V ± 0.1 V. Recorded as not met (bypassed).
- P3, button and KILL: loaded the build that waits 2 s after a press before pulling PWR_KILL low. Scope on PWR_INT, PWR_KILL, and the 3.3 V rail. A press only pulled PWR_INT low, the rail stayed up through the full 2 s wait, and U2 released EN 60 µs after KILL went low, inside the 50 ms limit. P3 met.
- P2, 5 V rail: not met (both U4 chips failed, December 3), so EN5 no longer switches the actuators.
- Scope timebase and voltage settings were not recorded.
---

## 2026-12-07: Results and next steps

**Objectives**
- Summarize the power subsystem results for the final report.
- Write down the fix for battery operation and the layout rules for a second board.

**Record**
- Power results, using the requirement order in the design document and the final report's Appendix A:
  - P1 (3.3 V rail within ±0.1 V over 3.0 V to 4.2 V): not met. U3 never held the rail; the breadboard regulator on USB gave 3.28 V at TP3 under load, so the demo was bypassed.
  - P2 (5 V rail): not met.
  - P3 (button press never cuts power by itself): met.
  - P4 (USB-C charging, stops when full): met.
  - P5 (battery reading within ±4%): not tested; the reading path works but the sweep was not run.
  - The low-battery save (a control subsystem requirement) was also not tested, because the pet never ran from its battery.
- Fix for battery operation:
  - AP2112K-3.3 on a SOT-23 breakout: pin 1 VIN to SYS (TP2), pin 2 GND to TP5, pin 3 EN to the LTC2955 EN line (U2 pin 7), pin 5 VOUT to TP3, 1 µF on VIN and VOUT. Remove U3 or lift its EN pin first.
  - Adafruit MiniBoost (TPS61023 module): IN to BAT (TP1), GND to TP5, OUT to TP4, EN on the same EN line, electrolytics on input and output.
  - Remove the USB-to-5 V jumper and the breadboard regulator first.
- Rev 2 layout rules: put each regulator's input and output capacitors against its pins before routing anything else, add ground vias in every exposed pad, keep vias out of fine-pitch pads, widen SYS, BAT, and 5 V beyond 0.2 mm, and add test points on EN_3V3 and the switch nodes.
- Final report (`docs/final_report.pdf`) [15]: wrote up the power subsystem with the team, Section 2.1 (design and tolerance analysis) and Section 3.2 (power verification and the converter failure analysis).
---

## 2026-12-09: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Final demo done on USB power with the breadboard 3.3 V regulator; verification results collected; final report and lab checkout in progress.
- Open items: None beyond the final report.
---

## References

[1] BQ2407x 1.5-A USB-Friendly Li-Ion Battery Charger and Power-Path Management IC, datasheet, Texas Instruments. [Online]. Available: https://www.ti.com/lit/ds/symlink/bq24074.pdf

[2] TPS6302x High Efficiency Single Inductor Buck-Boost Converter, datasheet, Texas Instruments. [Online]. Available: https://www.ti.com/lit/ds/symlink/tps63021.pdf

[3] TPS61023 3.7-A Boost Converter with 0.5-V Ultra-Low Input Voltage, datasheet, Texas Instruments. [Online]. Available: https://www.ti.com/lit/ds/symlink/tps61023.pdf

[4] LTC2955 Pushbutton On/Off Controller with Automatic Turn-On, datasheet, Analog Devices. [Online]. Available: https://www.analog.com/media/en/technical-documentation/data-sheets/2955fa.pdf

[5] N20 Motor with Encoder and Cable (Pair), ROB-28633, SparkFun Electronics. [Online]. Available: https://cdn.sparkfun.com/assets/a/3/9/9/9/28633_datasheet_N20_Motor_With_Encoder_and_Cable_pair.pdf

[6] Lithium Ion Polymer Battery, 3.7 V 2500 mAh, product 328, Adafruit Industries. [Online]. Available: https://www.adafruit.com/product/328

[7] AN-1149 Layout Guidelines for Switching Power Supplies, application report SNVA021C, Texas Instruments. [Online]. Available: https://www.ti.com/lit/an/snva021c/snva021c.pdf

[8] Universal Serial Bus Type-C Cable and Connector Specification, USB Implementers Forum. [Online]. Available: https://www.usb.org/document-library/usb-type-cr-cable-and-connector-specification-release-24

[9] ECE 445 Safety Guidelines, University of Illinois Urbana-Champaign. [Online]. Available: https://courses.grainger.illinois.edu/ece445/guidelines/safety.asp

[10] Office of the U.S. Surgeon General, "Our epidemic of loneliness and isolation," U.S. Department of Health and Human Services, 2023. [Online]. Available: https://www.hhs.gov/sites/default/files/surgeon-general-social-connection-advisory.pdf

[11] W. Moyle et al., "Use of a robotic seal as a therapeutic tool to improve dementia symptoms: A cluster-randomized controlled trial," Journal of the American Medical Directors Association, vol. 18, no. 9, pp. 766-773, 2017.

[12] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: ECE 445 project proposal," Sep. 2026 (`docs/proposal.pdf`).

[13] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: ECE 445 design document," Oct. 2026 (`docs/design_document.pdf`).

[14] M. Naidu, "Purrceptron individual progress report," Nov. 2026 (`docs/progress_report_megna.docx`).

[15] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: A low-cost robotic companion pet," ECE 445 final report, Dec. 2026 (`docs/final_report.pdf`).
