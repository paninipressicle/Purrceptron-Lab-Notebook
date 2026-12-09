# Vinny Smith: Lab Notebook

**Purrceptron, ECE 445 Fall 2026, Team 34**
Role: PCB layout, shell and chassis CAD, mechanical assembly.

Compiled December 7, 2026 from the team's dated records: chat history, file dates, the design document, the KiCad project, and the shell CAD releases. Where a record shows only the week, the entry uses a day in that week.

---

## 2026-10-08: PCB layout finished and ordered

**Objectives**
- Lay out the board from the revision B schematic for the October 8 order.

**Record**
- Two-layer board, 90 × 80 × 1.6 mm (`hardware/kicad/purrceptron.kicad_pcb`).
- ESP32-S3 module at the top edge, test points TP1 to TP5 (BAT, SYS, 3.3 V, 5 V, GND) along the bottom edge, USB-C (J1) at the back so the cable exits the rear of the shell.
- Layout saved and the PCB ordered the same day with the team.

---

## 2026-10-15: 2 mm test wall

**Record**
- Printed a flat 2 mm PLA test wall so Neel and Megna could test touch through the planned shell thickness on the development board.

---

## 2026-11-25: Shell and chassis CAD, versions 1 and 2

**Objectives**
- Model a hand-sized shell that holds the touch pads, PCB, battery, speaker, face, tail servo, and two N20 motors.
- Fix the fits that depend on purchased parts.

**Record**
- Version 1 (`Purrceptron_Shell_v1`): 132 mm body, motor cradles with screw-down caps, servo on two bosses for its tab screws, a 14 × 8.5 mm USB-C opening, M3 screws in three lengths.
- Design limits from the design document: fits a 15 × 12 × 10 cm box, 400 g or less, wall over each pad 2 mm or less, no opening over 5 mm near moving parts.
- Version 2 (`Purrceptron_Shell_v2`):
  - Each N20 gearbox face screws to an upright bracket with its own two M1.6 holes (slots take 7.8 mm to 10.2 mm spacing). Motor caps removed.
  - Servo located by the top of its gear housing and its shaft through a 7.5 mm hole, held by a printed clip with one M3 screw, so the unpublished tab dimensions no longer matter.
  - Panel-mount USB-C extension with a printed bezel; body lengthened to 139 mm for the 90° plug behind J1.
  - Speaker and battery seats sized from Adafruit's CAD models, held with hook-and-loop straps. Face bracket clamps any LED stack from 6.5 mm to 9.5 mm.

![Figure 1](03_exploded.png)

*Figure 1. Exploded view of the shell, base, and small parts.*

---

## 2026-11-27: Shell version 2.1 and build guide

**Record**
- All eight M3 screws changed to the free M3 × 10 mm flat-head from the self-service drawers, each head flush in a 90° countersink. Every joint rechecked so no screw bottoms out (6.0 mm to 8.0 mm of thread engaged).
- Skid screw moved onto a 2 mm boss; servo clip block 4 mm tall; shell bosses 1 mm taller and 1 mm inward.
- Checks against the board layout and purchased-part models: overall 148.6 × 114 × 97.5 mm, estimated 370 g with electronics, 1.6 mm wall over every pad (2.0 mm elsewhere), gaps of 4.3 mm or less, tail clears the body through 60° each side.
- Exported the final STEP, STL, and 3MF files and wrote the build guide, print settings, and fit test plate (`mechanical/shell_v2.1/README.md`).

![Figure 2](04_section.png)

*Figure 2. Section view of the assembly.*

![Figure 3](08_touch_pads.png)

*Figure 3. Touch pad pockets: head, three along the back, both sides, chest, and belly.*

![Figure 4](10_motor_mounted.png)

*Figure 4. N20 motor screwed to its bracket.*

---

## 2026-12-03: Print and assembly

**Record**
- Printed the shell and base and assembled them with the PCB, battery, speaker, motors, face, and touch pads, following the v2.1 build guide.
- Assembled pet handed off for the motor and face tests on December 4.

---

## 2026-12-04: Tail

**Record**
- Tail epoxied to the servo horn. The tail was disabled in firmware while the epoxy cured, so it did not move during the demo.
