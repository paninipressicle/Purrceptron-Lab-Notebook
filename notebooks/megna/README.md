# Megna Naidu: Lab Notebook

**Purrceptron, ECE 445 Fall 2026, Team 34**
Role: power circuit design and component values, PCB assembly, power bring-up and testing with Neel.

Compiled December 7, 2026 from the team's dated records: chat history, file dates, the design document, the progress report, and the bring-up log. Where a record shows only the week, the entry uses a day in that week.

---

## 2026-10-02: Power circuit values and battery sag analysis

**Objectives**
- Set the component values for the charger, both converters, the power controller, and the battery monitor.
- Check the battery voltage margin under the worst-case load for the design document.

**Record**
- Charger (BQ24074): USB500 mode (EN2 low, EN1 high), so any laptop port can charge the pet. ISET sets the programmed ceiling:

  **(1)** I_CHG = K_ISET / R_ISET = 890 AΩ / 1.0 kΩ = 0.89 A

  The 500 mA input limit sets the real current, about 0.45 A, so an empty 2500 mAh cell needs about 5.6 h in constant current. R32 = 68 kΩ sets the timers:

  **(2)** t_PRECHG = 48 s/kΩ × 68 kΩ ≈ 54 min, t_MAXCHG = 10 × t_PRECHG ≈ 9.1 h

  Charging ends at about 89 mA (10% of the programmed current) with the cell at 4.20 V. RT1 (10 kΩ NTC) pauses charging outside the temperature window.
- 3.3 V (TPS63021): fixed-output version, no feedback divider. PS/SYNC tied to SYS for fixed-frequency switching, so ripple stays predictable for touch sensing. L1 = 1.5 µH, two 10 µF in, 22 µF out.
- 5 V (TPS61023) from BAT:

  **(3)** V_OUT = 0.595 V × (1 + 732 kΩ / 100 kΩ) = 4.95 V

  Worst case with the reference at 580 mV to 610 mV and 1% resistors: 4.74 V to 5.17 V, inside 4.70 V to 5.20 V. EN5 has a 100 kΩ pull-down; with EN low the output disconnects from the battery.
- Power controller (LTC2955-1) timing:

| Event | Time |
|---|---|
| Button held before turn-on | 32 ms |
| Window for KILL to go high after turn-on | 512 ms (304 ms to 720 ms) |
| KILL low to EN released | 60 µs maximum |
| Lockout after EN released | about 1 s |
| Button held to force power off | about 5.3 s (C5 = 1 µF) |

- Battery monitor: 1 MΩ / 1 MΩ divider, 0.5 × BAT, 2.1 µA at 4.2 V.
- Sag analysis: worst case is driving with the face on and a sound playing at the 3.60 V save trigger, P = 6.58 W from the cell. With a −4% reading error the cell may be at 3.46 V; with 0.25 Ω source resistance:

  **(4)** V_T = (V_cell + √(V_cell² − 4PR)) / 2 = 2.89 V

  That is 0.09 V above the 2.8 V cutoff, and the largest tolerable source resistance is 0.28 Ω. Moving the tail at the same time would pull V_T to 2.69 V, so the tail never moves while the wheels run.

![Figure 1](sch_charger.png)

*Figure 1. Charger, USB-C input, status LEDs, and battery divider.*

![Figure 2](sch_regulators.png)

*Figure 2. LTC2955 (U2), TPS63021 (U3), and TPS61023 (U4).*

---

## 2026-10-05: Design review

**Record**
- Design review with the team.

---

## 2026-10-08: PCB order

**Record**
- PCB ordered with the team.

---

## 2026-10-16: Power test firmware and touch tests (with Neel)

**Record**
- Power test firmware with Neel (`firmware/tests/pcb_power_test`) for EN5, KILL, and the battery reading.
- Touch tests on an ESP32-S3 development board, bare tape and then behind a 2 mm printed wall. A fingertip raised the reading well above baseline in both cases.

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

---

## 2026-11-02: U3 failure analysis (with Neel)

**Objectives**
- Find out why the 3.3 V rail does not come up.

**Record**
- U3 (TPS63021, first chip) did not regulate: EN 4.3 V, both VIN pins 4.3 V, ground and exposed pad confirmed in diode mode, but the switch node sat at 0.00 V to 0.01 V and the output at 0.3 V to 0.4 V with only 10 mA load.
- Cause found in the layout: C6 and C7 ended up in the column of SYS capacitors beside the charger, 43 mm from U3, while TI calls for 10 µF as close as possible to VIN and PGND. With about 40 nH of loop inductance, a 2 A step in 10 ns gives L di/dt = 8 V, which on top of 4.3 V exceeds the 7 V absolute maximum on VIN.
- The schematic note said to place C6, C9 to C11, and L1 tight to U3; the placement was not checked before the order.
- Rest of the board brought up from bench supplies: 3.3 V into TP3, 5 V into TP4, grounds at TP5. Neel's actuator tests ran on this setup the same day.

![Figure 3](u3_layout.png)

*Figure 3. Layout around U3. The nearest 10 µF input capacitors are about 43 mm away, and the exposed pad has no ground vias.*

![Figure 4](u3_pinout.png)

*Figure 4. U3 (DFN-14) pin map used for probing.*

---

## 2026-11-03: Progress report and replacement parts

**Record**
- Submitted the individual progress report (`docs/progress_report_megna.docx`).
- Replacement U2, U3, and U4 ordered from Mouser. Planned rework: a 10 µF capacitor from the SYS via beside U3 to the ground pad of C9, and a ceramic capacitor at the U4 output.

---

## 2026-11-30: U2, U3, and U4 rework (with Neel)

**Objectives**
- Replace U2 and U3, place U4, and get both rails running from the board.

**Record**
- U2 replaced and verified: SW1 raises EN (3.72 V on USB), and U2 times out correctly when 3.3 V does not come up.
- Second U3 never regulated.
- U4 placed; diode check confirmed orientation (R10 left pad to TP5 reads OL).

---

## 2026-12-01: Third U3 (with Neel)

**Record**
- Removed the second U3; pin 14's pad (PG, unused) came off with it.
- Third U3 soldered just after midnight. It switches but cannot hold the rail: with nothing on TP3, tapping SW1 makes TP3 jump and fall to 0 V within about 0.5 s, after which U2 turns EN off because KILL never rises. With the bench at 3.00 V on TP3, tapping SW1 lifts TP3 to 3.15 V.
- Layout findings: every SYS capacitor is about 5 cm from U3, reached through 7 cm to 9 cm of 0.2 mm trace and about nine vias; VINA has no local 0.1 µF; U3's exposed pad has no vias (11.5 mm of 0.2 mm trace to the ground plane).

![Figure 5](u2_en_location.png)

*Figure 5. U2 EN location used when probing the enable line.*

---

## 2026-12-03: U4 failures and the demo power bypass (with Neel)

**Record**
- The first U4 under power put out 5.6 V instead of 4.95 V (13% high) and then overheated; the second also failed. An output above the setpoint points to the feedback path, most likely the FB solder joint. U4's output capacitors are 34 mm to 37 mm away and its input capacitor about 56 mm away.
- Demo power: a jumper feeds USB VBUS to the 5 V rail, and a linear regulator on a breadboard makes 3.3 V from USB. The LTC2955 soft power latch still handles power-off.

---

## 2026-12-07: Results and next steps

**Record**
- Power results: P1 (3.3 V) met only with the breadboard regulator, P2 (5 V) not met, P3 (button and KILL) met, P4 (charging) met, P5 (low-battery save) not tested.
- Fix for battery operation:
  - AP2112K-3.3 on a SOT-23 breakout: pin 1 VIN to SYS (TP2), pin 2 GND to TP5, pin 3 EN to the LTC2955 EN line (U2 pin 7), pin 5 VOUT to TP3, 1 µF on VIN and VOUT. Remove U3 or lift its EN pin first.
  - Adafruit MiniBoost (TPS61023 module): IN to BAT (TP1), GND to TP5, OUT to TP4, EN on the same EN line, electrolytics on input and output.
  - Remove the USB-to-5 V jumper and the breadboard regulator first.
- Rev 2 layout rules: put each regulator's input and output capacitors against its pins before routing anything else, add ground vias in every exposed pad, keep vias out of fine-pitch pads, widen SYS, BAT, and 5 V beyond 0.2 mm, and add test points on EN_3V3 and the switch nodes.
