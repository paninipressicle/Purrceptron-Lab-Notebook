# Purrceptron shell and chassis, v2.1

Two main prints (top shell and base plate) plus small parts, for a Bambu Lab P1S with a 0.4 mm nozzle. Part dimensions come from published sources (listed at the end). Where a dimension is not published anywhere, the design avoids depending on it or accepts a range, and the end of this guide says which.

![front](images/01_front.png)

## What changed in v2.1

v2.1 is v2 with the screws settled. All eight M3 screws are now the same free part from the ECE 445 self-service drawers, and every joint was rechecked so no screw can bottom out.

- Every M3 head sits flush in a 90 degree countersink (base plate underside, face bracket, servo clip block, skid boss).
- The skid screw now starts on a 2 mm boss. In v2 an M3 x 10 there would have stopped only 0.2 mm from the bottom of its hole.
- The servo clip block is 4 mm tall instead of 6, so its screw gets 6 mm of thread instead of 4.
- The shell bosses for the base screws are 1 mm taller with deeper holes, and moved 1 mm inward so the countersinks stay clear of the plate edge.

![screw map](images/15_screw_map.png)

## Screws

| Screw | Qty | Where to get it |
| --- | --- | --- |
| M3 x 10 mm flat-head (countersunk) Phillips | 8, take 10 | Free. ECE 445 self-service drawers, Cabinet 3, Drawer 15 ("M3 x 10mm Flat Phillips"). The drawer list's length column says 1mm, which is a typo for 10 mm. |
| M1.6 x 3 mm pan-head Phillips | 4 | Pololu item 1954, a 6-pack made for this gearbox face (zinc-plated steel, $3.71). Not in the drawer list or the ECE Supply Center catalog. |
| The USB-C cable's own 2 screws | 2 | Come with the cable |

The servo's own tab screws are not used. The horn screw comes in the servo bag.

Every M3 joint, measured on the model with the head flush in its countersink:

| Joint | Qty | Head side | Passes through | Threads into | Thread engaged | Hole left past the tip |
| --- | --- | --- | --- | --- | --- | --- |
| Shell to base | 4 | under the base plate | base plate, 2 mm | shell boss, 2.7 mm hole | 8.0 mm | 1.5 mm |
| Face bracket | 2 | back of the bracket | bracket, 2.5 mm | boss behind the face, 2.7 mm hole | 5.7 mm (4.2 to 7.2 depending on matrix height) | over 4 mm |
| Servo clip | 1 | under the seat block in the shell | block, 4 mm | clip, 2.7 mm hole | 6.0 mm | 2.0 mm |
| Skid | 1 | top of the boss inside the base | boss and plate, 4 mm | skid, 2.7 mm hole | 6.0 mm | 1.5 mm |

A flat-head screw's length includes the head, so with the head flush the tip always ends exactly 10 mm from the surface. The holes are 2.7 mm, so the machine screw forms its own thread in the PLA. Drive each one until the head is flush and stop. If you use pan-head M3 x 10 instead, they also fit; the head sits slightly down inside the countersink and the numbers above stay within 0.4 mm.

The M1.6 x 3 goes through 1.6 mm of plastic under each head, leaving 1.4 mm in the gearbox thread. The heads sit in recesses, so they stay below the bracket surface next to the wheel.

## What changed from v1 (in v2)

| Area | v1 | v2 |
| --- | --- | --- |
| N20 motors | Cradle and screw-down caps | Each gearbox face screws to an upright bracket with the motor's own two M1.6 holes. Caps removed. |
| Servo | Two bosses for the servo's tab screws (hole spacing was assumed) | The top of the gear housing sits on the inside of the back wall, the shaft centers itself in a 7.5 mm hole, and a printed clip with one M3 screw holds it. Tab spacing, tab thickness and shaft position are not needed. |
| USB-C | 14 x 8.5 mm hole for your cable to reach the board | Panel-mount USB-C extension. 90 degree end plugs into J1, female end screws into the back with a printed bezel. |
| Body length | 132 mm | 139 mm. The extra 7 mm at the back gives the 90 degree plug room behind J1. The tail now curls forward over the back, so overall length stays under 150. |
| Speaker | 70 x 30 x 17, snap hooks | Adafruit's CAD model (19.7 mm tall). Sits on 4 pads with pegs in its corner holes, held by a strap. |
| Battery | 50 x 60 x 7.3 | Seat fits 50 x 61 x 7.9 (the larger of Adafruit's listing and CAD model), held by a strap. |
| LED face | Matrix stack 7.0 mm | Adafruit's CAD shows 8.0 mm. The bracket now clamps any stack from 6.5 to 9.5 mm. |
| Screws | M3 x 6, x 8, x 10 | One M3 part (flat-head x 10, free from the drawers) plus four M1.6 x 3 for the motors |

## What's in this folder

| Folder | Contents |
| --- | --- |
| `3mf/` | Ready-made plates for Bambu Studio. Open these first. |
| `stl/` | Every part on its own, already in print orientation. |
| `step/` | Every part in its assembled position, plus `purrceptron_v2.1_assembly_with_electronics.step` with the PCB, battery, motors, speaker, servo, LED face, and USB-C cable for checking fit in Fusion, Onshape, or SolidWorks. |
| `images/` | Renders, section view, close-ups, touch pad map. |
| `source/` | Parametric CadQuery source. Change a number in `purr_cad.py`, then run `python export.py` to regenerate everything. `ref/` holds Adafruit's speaker and LED matrix CAD models (MIT license, file included). |

## Size and weight

| Check | Result | Limit |
| --- | --- | --- |
| Overall size (tail and ears included) | 148.6 x 114 x 97.5 mm | 150 x 120 x 100 mm |
| Printed parts | about 167 g | |
| Whole pet with electronics (estimate) | about 370 g | 400 g |
| Shell wall over every touch pad | 1.6 mm | 2.0 mm or less |
| Shell wall elsewhere | 2.0 mm | |
| Gaps around wheels, servo shaft, tail, plunger | 4.3 mm or less | under 5 mm |
| Tail wag that clears the body | up to 60 degrees each side | keep the firmware inside this |

The USB-C window is covered by the bezel and the cable's head behind it, so it is not an open gap.

## Print first: fit test (about 40 minutes)

`3mf/plate0_fit_test.3mf` has a copy of every fit that depends on a purchased part, plus the USB bezel.

![fit test](images/14_fit_test.png)

1. **Motor bracket.** Screw an N20 to the small upright plate with two M1.6 x 3 screws from the side with the recesses. Both heads should seat flat and the gearbox face should sit flat on the plate. If a screw stops before its head seats, it has reached the end of the motor's thread. Don't force it. Tell whoever edits the model, because `MB_UNDER_HEAD` needs to grow.
2. **Wheel bore.** The D bore presses onto the shaft with your thumb.
3. **M3 hole.** An M3 x 10 threads into the 2.7 mm hole in the round boss.
4. **M3 countersink.** The flat head of an M3 x 10 sits flush in the countersunk hole at the end of the slab, the same as under the base plate.
5. **Peg.** The 1.7 mm peg fits through a corner hole of the LED backpack.
6. **Plunger hole.** The 5 mm plunger (or any 5 mm rod) slides freely.
7. **USB-C.** Put the bezel on the outside of the slotted wall sample and the cable's female head behind it, then drive the cable's two screws through. If the screw spacing or the front of the head doesn't match the bezel, measure both. Set `USB_HOLE_SPACING` and `USB_NOSE` in `purr_cad.py` and reprint only the bezel (5 minutes). The shell opening takes screw spacings from 18 to 28 mm.
8. **Servo.** Push the servo's shaft through the round hole from the flat side. The top of the gear housing should sit flat against the plate. Press the horn on from the other side and check that it clears the plate.

## Print settings (Bambu Studio, PLA)

| Plate | Parts | Settings | Time |
| --- | --- | --- | --- |
| `plate1_shell_PLA_tree_supports.3mf` | Top shell | 0.20 mm Standard. **Wall loops 5** so the 2 mm walls print solid (this matters for touch sensing). Infill 15% gyroid. **Support: tree (auto), "On build plate only" on.** Brim 5 mm. | roughly 7 to 8 h |
| `plate2_base_and_small_parts_PLA_no_supports.3mf` | Base, 2 wheels, skid, servo clip, plunger, USB bezel, tail, face bracket. If the fit-test bezel already fits your cable, you can delete this bezel from the plate. | 0.20 mm Standard, wall loops 4, infill 20%, no supports | roughly 3 h |
| `optional_tires_TPU.3mf` | 2 tires | TPU 95A, slow. Only if you have no O-rings. | 15 min |

Print the shell rim-side down, exactly as the 3MF places it. Supports fill the roof, the head, and the servo guide, and come out through the open bottom. After removing them, lightly sand the 7 pad pockets inside the shell so the copper tape lies flat.

Clearances used: 0.25 mm per side for sliding fits (base plate in shell, PCB in clips), 0.3 to 0.5 mm for loose fits (plunger, pegs, battery and speaker seats), 2.7 mm holes for M3 screws threaded straight into PLA, 3.4 mm clearance holes with 90 degree countersinks 6.3 mm across for the flat heads, 2.0 mm clearance slots for M1.6. The wheel's D bore is drawn at the shaft's exact size; printed holes come out slightly small, which gives the press fit (fit test step 2).

## Other hardware (Amazon)

| Item | Qty used | Search for | Used for |
| --- | --- | --- | --- |
| USB-C panel-mount extension, male end 90 degree **up/down** angle, female end with 2 screw holes, 30 cm or shorter | 1 | "USB C 90 degree up down angle male to female panel mount extension screw" | charging and programming port. Its own 2 screws are used. Up and down angle both work because USB-C is reversible. Left/right angle will not fit. |
| Hook-and-loop cable ties, 12 to 13 mm wide, at least 150 mm long | 2 | "hook and loop cable ties 1/2 inch" | battery and speaker |
| Nitrile O-ring, 27 mm ID x 2 mm cross section (28 x 2 also works) | 2 | "nitrile O-ring 27mm ID 2mm" or a metric O-ring kit | wheel tires (or print the TPU tires) |
| 5 minute two-part epoxy | | "5 minute epoxy" | horn into the tail |
| Copper tape (already in the BOM) | | | 8 touch pads |
| Female-female jumper wires (already in the BOM) | 12 | | 8 pads to J4, 4 for the LED face to J5 |

From the servo bag you need the single-arm horn and the horn screw. The servo's two mounting screws are not used.

## Assembly

Order: base first, then the shell, then join them.

![exploded](images/03_exploded.png)

**Base**

1. **Motors.** Hold each motor with its gearbox face against the inside of its upright bracket, shaft through the round hole, encoder end toward the middle. From the wheel side, drive two M1.6 x 3 screws through the recessed slots into the gearbox face. Snug only. The slots let the screws find holes anywhere from 7.8 to 10.2 mm apart.
2. **Wheels.** Press a wheel onto each shaft, flat on flat, leaving about 1 mm to the bracket. Seat the O-rings.
3. **Skid.** Screw the skid on from inside with an M3 x 10, down through the small round boss behind the board area. If you get a Pololu 951 ball caster later, it bolts to the two small holes beside it instead.
4. **Speaker.** Set it cone side down on the four pads with the pegs in its corner holes. Run a strap through both loops and over the top.
5. **Battery.** Set it between the four corner guides with its lead toward the right side of the pet, where J2 is. Run a strap through both loops and over the top.
6. **Belly pad.** Lay the copper belly pad in the pocket at the rear of the plate (around the skid screw) and run its wire forward.
7. **PCB.** Press the board straight down until all 4 edge clips click, USB-C facing back. Plug in the battery (J2), speaker (J6), and both motors (J8, J9). To remove it, spread the two clips on one long edge and lift.
8. **USB-C cable, board end.** Plug the 90 degree end into J1 with the cable going **down** behind the board. Coil the spare cable behind the board.

![base](images/07_base_with_pcb.png)

**Shell**

9. **Touch pads.** Stick copper tape into the 7 pad pockets (head, 3 along the back, both sides, chest). Do the rearmost back pad before the servo goes in, because the servo clip sits under it. Solder or tape a wire to each pad and label it.
10. **LED face.** Solder the 4-pin header on the chip side of the backpack, pointing back. Put the backpack in the head with the matrices facing out through the two eye windows. Lay the face bracket over it so the 4 pegs go through the corner holes and the header sticks through the notch at one end. Drive 2 M3 x 10 from behind the bracket into the bosses beside the face until the matrices are snug against the front wall. The bosses stop short on purpose, so the bracket clamps the board whatever the matrix height.
11. **Servo.** From inside, push the servo's output shaft through the round hole in the back wall so the top of its gear housing sits flat on the wall and the case rests on the guide below it. Stand the clip on the block behind the bottom of the servo, with its lip over the case, and drive one M3 x 10 up through the block into the clip.
12. **USB-C cable, panel end.** Hold the bezel on the outside over the rectangular opening and the cable's female head inside, then drive the cable's two screws through the bezel and the wall into the head.
13. **Tail.** Fill the socket on the inside face of the tail with epoxy. Press the single-arm horn in, arm pointing up the tail, and let it cure. Center the servo, press the horn onto the spline with the tail straight up, and drive the horn screw through the hole in the tail.

![inside](images/12_shell_inside_servo_and_port.png)

**Join**

14. Connect the face (J5), servo (J7), and pad wires (J4) to the PCB. Keep the USB cable's coil clear of the clips.
15. Lower the shell straight down onto the base, USB-C port at the back. The base plate fits inside the shell rim.
16. Turn it over and drive 4 M3 x 10 up through the countersunk holes in the base into the shell, until the heads are flush.
17. With the pet upright, drop the power plunger into the hole on the back, head up. It rests on SW1, and pressing it turns the pet on.

![section](images/04_section.png)

## Touch pads

| Pad | Where | Pocket size |
| --- | --- | --- |
| Head | top of the head, between the ears | 24 x 24 mm |
| Back 1, 2, 3 | along the back, front to rear | 16 x 26 mm each |
| Left side, right side | middle of each side | 26 x 22 mm |
| Chest | front, below the eyes | 26 x 18 mm |
| Belly | base plate, rear, around the skid screw | 17.5 x 40 mm |

Every shell pocket leaves 1.6 mm of plastic between the pad and the outside. Keep the order of the back pads straight in firmware, since petting is detected front to back.

![pads](images/08_touch_pads.png)

## Where every part dimension came from

| Part | Dimensions used | Source |
| --- | --- | --- |
| N20 motor (SparkFun ROB-28633) | 12 x 10 mm gearbox, 3 mm D shaft 10 mm long, 41.5 mm overall | SparkFun product page |
| N20 gearbox face holes | 2 x M1.6, 4.5 mm each side of the shaft | Pololu micro metal gearmotor drawing (same N20 gearbox). SparkFun does not publish them. |
| N20 screw length | M1.6 x 3 through 1.6 mm of plastic | Pololu sells M1.6 x 3 screws for this gearbox face |
| M1.6 pan head | 3.2 mm diameter, 1.3 mm tall, max | ISO 7045 |
| Speaker (Adafruit 3351) | 70 x 30 x 19.7 mm, ears 1 mm above the cone face, holes 3.0 mm on 64 x 24 | Adafruit CAD model. The datasheet gives 70 x 30 +-0.3 and 16.5 +-0.5 tall, and the product page gives 3.4 mm holes on 63 x 24. The pegs fit both hole patterns, and the taller height is used for clearance. |
| Battery (Adafruit 328) | seat for 50 x 61 x 7.9 | Product page 50 x 60 x 7.3, Adafruit CAD model 47.7 x 61 x 7.9; the larger of each |
| SG92R servo | A 34.5 base to shaft top, B 22.8 case length, C 26.7 base to gear housing top, D 12.6 case width, E 32.5 over the tabs, F 16 base to tab underside | TowerPro SG92R product page. Its headline size is 23 x 12.2 x 27, so the seat fits 23 x 12.6. |
| LED backpack (16x8 1.2") | 72.39 x 32.0 mm, 2.0 mm holes at +-34.29, +-13.97, header at one end | Adafruit Eagle board file |
| LED matrices (1.2" 8x8) | front face 8.0 mm in front of the backpack board | Adafruit CAD model |
| USB-C extension | 18 mm screw spacing (bezel default) | SparkFun CAB-15455, the only seller that publishes it |
| PCB | 90 x 80 x 1.6 mm, every footprint, connector, test point, and through-hole pin | your KiCad file |
| Power switch SW1 (TE 1825910-6) | 5.0 mm actuator height off the board, sets the plunger length | DigiKey listing |

## What is not published, and how the design handles it

| Unknown | How v2 handles it |
| --- | --- |
| SG92R tab hole spacing, tab thickness, shaft position along the case, spline, horn shape | Not used. The servo is located by its gear housing top and its shaft. Shaft positions 4 to 8 mm from the near end of the case and tabs up to 3 mm thick fit. The horn sits in an oversize socket filled with epoxy. |
| N20 thread depth in the gearbox face | M1.6 x 3 leaves 1.4 mm in the thread (the same as Pololu's use). Fit test step 1 confirms it. |
| N20 face hole spacing on SparkFun's motor | Slotted holes take 7.8 to 10.2 mm. |
| N20 length behind the face, encoder board size, cable exit | Room is kept for 41.5 mm behind the face (in case SparkFun's 41.5 excludes the shaft), and nothing on the base sits between the two motors. |
| N20 bushing diameter | Shaft hole is 5.4 mm. |
| USB-C cable: head size, screw spacing, 90 degree plug size | The shell opening takes 18 to 28 mm screw spacing. The bezel holds the cable-specific numbers and reprints in 5 minutes. The space behind J1 is 9.4 deep x 14 wide x 24 tall for the 90 degree plug. |
| Speaker height (16.5 vs 19.7) and hole spacing (63 vs 64) | Strap retention works for either height; pegs fit both hole patterns. |
| Matrix height above the backpack | Bracket clamps 6.5 to 9.5 mm. |

## How it was checked

Every printed part was checked against the board layout (every footprint courtyard, connector and plug height, and the through-hole pins under the board), Adafruit's CAD models of the speaker and LED matrix, and envelopes of every other purchased part sized to the largest published value. Nothing overlaps except intended contacts: pegs in holes, the wheel bore flat on the shaft, and the servo clip's crush ribs. The shell, with everything it carries, lowers straight onto the finished base without hitting anything. The tail clears the body through 60 degrees of wag each side. Every printed STL is a closed solid.
