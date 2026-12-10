# Vinny Smith: Lab Notebook

**Purrceptron, ECE 445 Fall 2026, Team 34**
Role: PCB layout, shell and chassis CAD, mechanical assembly.

Compiled December 7, 2026 from the team's dated records: chat history, file dates, the design document, the KiCad project, and the shell CAD releases. Entries marked (approximate) were dated from the weekly schedules in the progress reports and the final report: the work happened in that week, but the exact day was not recorded. Test results are the ones reported in the final report (`docs/final_report.pdf`, Appendix A); instrument settings that were not written down at the time are marked as not recorded. Weekly TA check-ins with Denghan Xiong were on Wednesdays: we met in person when we had open questions or a detail to discuss, and otherwise sent our progress by email. Each check-in entry lists the progress we reported and the open items that week; which weeks were in person and the TA's replies were not written down at the time, except where an entry notes his feedback.

---

## 2026-09-03 (approximate): Project idea and request for approval

**Objectives**
- Agree on a project idea with Megna and Neel and submit the request for approval.

**Record**
- Idea: a hand-sized robot pet that reacts to touch and remembers how it has been treated, for people who cannot keep a real pet.
- My area: the shell, drive chassis, and PCB layout.
---

## 2026-09-10 (approximate): Shell sketches; team contract

**Objectives**
- Sketch a shell that can hold the electronics and be handled safely.
- Sign the team contract.

**Record**
- Rounded, hand-sized shell, printed in two halves that screw together so the pet can be opened to charge, program, or repair.
- Touch pads stuck to the inside of the wall, so the wall over each pad must be thin.
- Battery flat under the PCB to keep the weight low; two drive wheels on one axis near the front and a ball caster at the rear; tail servo at the back.
- Target envelope: fits a 15 × 12 × 10 cm box.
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

## 2026-09-17 (approximate): Proposal: mechanical subsystem and safety

**Objectives**
- Write the mechanical subsystem and safety parts of the proposal.

**Record**
- No camera opening needed in the shell; the camera was dropped after the TA's September 16 feedback.
- Mechanical subsystem in the proposal [3]: a rounded, hand-sized printed enclosure holding the electrodes, PCB, battery, and speaker; a drive chassis with two gearmotors, wheels, and a ball caster; printed linkages from the servos to the head and tail.
- Safety: the lithium polymer cell (protected cell, course battery guidelines), pinch points near the wheels and tail, and small parts that could come off. The small parts test in 16 CFR 1501 [5] is the reference for anything that can detach.
---

## 2026-09-23: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Proposal draft reviewed as a team; power parts chosen; plan to replace the MPR121 with the ESP32-S3's built-in touch channels.
- Open items: Whether built-in touch sensing is reliable through a printed wall.
---

## 2026-09-24 (approximate): Proposal review; PCB footprints

**Objectives**
- Review the proposal with the team.
- Start the footprint library for the PCB.

**Record**
- Proposal review with the team.
- Started checking footprints for the power ICs, connectors, and module against the land patterns in their datasheets, since several packages (DFN and leadless parts) are easy to get wrong.
---

## 2026-09-30: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Proposal submitted with the 5 V rail added (September 28); schematic and design document in progress.
- Open items: Design document and design review preparation.
---

## 2026-10-01 (approximate): PCB layout and design document

**Objectives**
- Start the board layout from Neel's schematic.
- Write the physical design part of the design document.

**Record**
- Board outline sized to sit on standoffs in the middle of the body with the battery under it.
- Design document, physical design section: shell in two halves, LED face behind the front of the head, speaker in the front of the body, PCB on standoffs with the battery under it, drive wheels on one axis at the front and a ball caster at the rear, tail servo screwed to the back, whole pet inside 15 × 12 × 10 cm [1].
- Mechanical requirements written: wall over each pad 2 mm or less, fits the 15 × 12 × 10 cm box and weighs 400 g or less, no opening over 5 mm near the wheels or tail and no small detachable parts [1].
---

## 2026-10-07: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Design review held October 5; revision B schematic done; PCB order going in October 8.
- Open items: Items from the design review: what counts as a big mood change for saving, whether to keep two save copies, keeping the amplifier off while the pet is off.
---

## 2026-10-08: PCB layout finished and ordered

**Objectives**
- Lay out the board from the revision B schematic for the October 8 order.

**Record**
- Two-layer board, 90 × 80 × 1.6 mm (`hardware/kicad/purrceptron.kicad_pcb`).
- ESP32-S3 module at the top edge, test points TP1 to TP5 (BAT, SYS, 3.3 V, 5 V, GND) along the bottom edge, USB-C (J1) at the back so the cable exits the rear of the shell.
- Layout saved and the PCB ordered the same day with the team.

---

## 2026-10-14: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: ESP32-S3 development board uploading; parts ordered, with the LSM6DSO replacing the out-of-stock LSM6DSO32.
- Open items: Part substitutions after the PCB was fixed.
---

## 2026-10-15: 2 mm test wall

**Objectives**
- Give the team a sample of the planned shell wall to test touch sensing through.

**Record**
- Printed a flat 2 mm PLA test wall so Neel and Megna could test touch through the planned shell thickness on the development board.

---

## 2026-10-21 (approximate): Shell and chassis CAD, version 1

**Objectives**
- Model a hand-sized shell that holds the touch pads, PCB, battery, speaker, face, tail servo, and two N20 motors.

**Record**
- Version 1: 132 mm body, motor cradles with screw-down caps, servo on two bosses for its tab screws, a 14 × 8.5 mm USB-C opening, M3 screws in three lengths.
- Design limits from the design document [1]: fits a 15 × 12 × 10 cm box, 400 g or less, wall over each pad 2 mm or less, no opening over 5 mm near moving parts.
---

## 2026-10-21: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Touch sensed through a 2 mm printed wall on the development board; mood model and flash saving written; shell version 1 in CAD.
- Open items: None beyond the schedule.
---

## 2026-10-28 (approximate): First shell and base prints

**Objectives**
- Print version 1 and check how the purchased parts fit.

**Record**
- Printed the version 1 shell and base in PLA.
- Fits that depended on purchased-part dimensions needed rework: holding the N20 motors with caps, locating the servo by its tab screws (the tab dimensions are not published), and reaching the USB-C connector from outside the shell. These became the version 2 changes.
---

## 2026-10-28: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Parts checklist done; first shell and base prints; board assembly (stencil and reflow) planned for the end of the week.
- Open items: Assembly running about a week behind the schedule.
---

## 2026-11-04 (approximate): Motor brackets and servo mount

**Objectives**
- Redesign the motor and servo mounts so they do not depend on unpublished dimensions.

**Record**
- Each N20 gearbox face screws to an upright bracket with its own two M1.6 holes (slots take 7.8 mm to 10.2 mm spacing). Motor caps removed.
- Servo located by the top of its gear housing and its shaft through a 7.5 mm hole, held by a printed clip with one M3 screw, so the unpublished tab dimensions no longer matter.
---

## 2026-11-04: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Board brought up: charger works, U2 was destroyed by a rotated placement, U3 does not regulate. Rest of the board running from bench supplies; I2C devices, servo, motors, and speaker work. Individual progress reports submitted November 3.
- Open items: U3 failure traced to input capacitor placement; replacement chips ordered.
---

## 2026-11-11 (approximate): Shell version 2 prints and fit tests

**Objectives**
- Finish version 2 and test the fits on a print.

**Record**
- Panel-mount USB-C extension with a printed bezel; body lengthened to 139 mm for the 90° plug behind J1.
- Speaker and battery seats sized from Adafruit's CAD models [2], held with hook-and-loop straps. Face bracket clamps any LED stack from 6.5 mm to 9.5 mm.
- Printed version 2 and fit-tested the brackets, servo clip, and seats.

![Figure 1](03_exploded.png)

*Figure 1. Exploded view of the shell, base, and small parts.*
---

## 2026-11-11: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Battery charging test passed (0.45 A, stops at 4.20 V); pick-up detection and mood display in firmware; shell version 2 printed and fit-tested.
- Open items: Waiting on the replacement power chips.
---

## 2026-11-18 (approximate): Shell version 2.1 revisions

**Objectives**
- Use only free screws and fix the remaining fits.

**Record**
- All eight M3 screws changed to the free M3 × 10 mm flat-head from the self-service drawers, each head flush in a 90° countersink. Every joint rechecked so no screw bottoms out (6.0 mm to 8.0 mm of thread engaged).
- Skid screw moved onto a 2 mm boss; servo clip block 4 mm tall; shell bosses 1 mm taller and 1 mm inward.
- Wall over each pad thinned from 2.0 mm to 1.6 mm (about 25% more touch signal, from Neel's estimate in his October 16 entry).
---

## 2026-11-18: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Replacement power chips in hand; face and sound code written; shell version 2.1 revisions.
- Open items: Rework of U2, U3, and U4 planned for after fall break.
---

## 2026-11-27: Shell version 2.1 checks and build guide

**Objectives**
- Check the v2.1 model against every mechanical requirement.
- Release the print files and a build guide.

**Record**
- Checks against the board layout and purchased-part models: overall 148.6 × 114 × 97.5 mm, estimated 370 g with electronics, 1.6 mm wall over every pad (2.0 mm elsewhere), gaps of 4.3 mm or less, tail clears the body through 60° each side.
- Exported the final STEP, STL, and 3MF files and wrote the build guide, print settings, and fit test plate (`mechanical/shell_v2.1/README.md`).

![Figure 2](04_section.png)

*Figure 2. Section view of the assembly.*

![Figure 3](08_touch_pads.png)

*Figure 3. Touch pad pockets: head, three along the back, both sides, chest, and belly.*

![Figure 4](10_motor_mounted.png)

*Figure 4. N20 motor screwed to its bracket.*

![Figure 5](14_fit_test.png)

*Figure 5. Fit test plate: motor bracket slots, servo shaft hole, screw bosses, countersinks, and the USB-C bezel, printed before the full shell to check fits.*
---

## 2026-11-30: Mock demo

**Objectives**
- Mock demo with the team.

**Record**
- Mock demo with the team.
---

## 2026-12-02: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Mock demo held November 30. Second U3 failed on November 30 and the third on December 1; firmware and shell ready for assembly.
- Open items: Fallback power for the demo if the converters cannot be fixed.
---

## 2026-12-03: Print and assembly

**Objectives**
- Print the v2.1 shell and base and assemble the pet.

**Record**
- Printed the shell and base and assembled them with the PCB, battery, speaker, motors, face, and touch pads, following the v2.1 build guide.
- Before the copper tape went on, measured the wall at each of the eight pad pockets with calipers: 1.7 mm at most (designed 1.6 mm), under the 2 mm limit. Mechanical requirement met.
- Assembled pet handed off for the motor and face tests on December 4.

---

## 2026-12-04: Tail

**Objectives**
- Attach the tail to the servo.

**Record**
- Tail epoxied to the servo horn. The tail was disabled in firmware while the epoxy cured, so it did not move during the demo.

---

## 2026-12-04 (approximate): Mechanical verification

**Objectives**
- Check the finished pet against the size, weight, and safety requirements.

**Record**
- Results as reported in the final report [4]. Size and weight: ruler and kitchen scale. 149 × 114 × 98 mm and 382 g, inside 15 × 12 × 10 cm and 400 g (CAD estimate was 148.6 × 114 × 97.5 mm and 370 g). Met.
- Openings and small parts: pushed a 5 mm hex key at every gap near the wheels, servo, and tail; it fit none of them (CAD maximum 4.3 mm). Pulled on the tail, ears, and skid by hand; nothing came off [5]. Met.
---

## 2026-12-09: Weekly TA check-in

**Objectives**
- Report the team's progress to our TA and raise any open questions.

**Record**
- Progress reported: Final demo done on USB power with the breadboard 3.3 V regulator; verification results collected; final report and lab checkout in progress.
- Open items: None beyond the final report.
---

## References

[1] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: ECE 445 design document," Department of Electrical and Computer Engineering, University of Illinois Urbana-Champaign, Oct. 2026 (`docs/design_document.pdf`).

[2] Adafruit CAD Parts library, Adafruit Industries. [Online]. Available: https://github.com/adafruit/Adafruit_CAD_Parts (models used: `mechanical/shell_v2.1/source/ref/`)

[3] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: ECE 445 project proposal," Sep. 2026 (`docs/proposal.pdf`).

[4] M. Naidu, N. Rajesh, and V. Smith, "Purrceptron: A low-cost robotic companion pet," ECE 445 final report, Dec. 2026 (`docs/final_report.pdf`).

[5] 16 CFR Part 1501, Method for Identifying Toys and Other Articles Intended for Use by Children Under 3 Years of Age Which Present Choking, Aspiration, or Ingestion Hazards Because of Small Parts, U.S. Consumer Product Safety Commission. [Online]. Available: https://www.ecfr.gov/current/title-16/chapter-II/subchapter-C/part-1501
