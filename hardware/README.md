# Hardware

- `kicad/`: KiCad project, six schematic sheets (charger, regulators, control, sensing, display and audio, motion) and the two-layer 90 × 80 mm PCB. `kicad/gen/` holds the Python part list the sheets were generated from. See `kicad/README.md` for the revision B changes.
- `purrceptron_schematic.pdf`: the schematic as a PDF.

Parts built differently from the schematic: LSM6DSO instead of LSM6DSO32, ESP32-S3-WROOM-1-N16 instead of N16R8, 499 Ω touch resistors instead of 470 Ω, and an Adafruit 2041 face.

## Power IC status

| Part | Status |
|---|---|
| U1 BQ24074 charger | Works. Green LED on USB, SYS 4.3 V to 4.5 V. |
| U2 LTC2955 power controller | Works after one replacement (the first was placed rotated 180° and destroyed). |
| U3 TPS63021 3.3 V buck-boost | Three chips; none holds the rail. Bypassed. |
| U4 TPS61023 5 V boost | Two chips failed (one put out 5.6 V, then overheated). Bypassed. |

Demo bypass: a jumper feeds USB VBUS to the 5 V rail (TP4), and a linear regulator on a breadboard makes 3.3 V (TP3) from USB.

## Fix for battery operation

1. Remove the USB-to-5 V jumper and the breadboard regulator. Remove U3 or lift its EN pin (pin 12).
2. 3.3 V: AP2112K-3.3 on a SOT-23 breakout. Pin 1 VIN to SYS (TP2), pin 2 GND to TP5, pin 3 EN to the LTC2955 EN line (U2 pin 7), pin 5 VOUT to TP3, 1 µF on VIN and VOUT. It holds 3.3 V while SYS stays above about 3.5 V.
3. 5 V: Adafruit MiniBoost (TPS61023 module). IN to BAT (TP1), GND to TP5, OUT to TP4, EN on the same EN line, electrolytics on input and output.

## Probing

- Hold the board with the ESP32 at the top. TP1 to TP5 along the bottom edge, left to right: BAT, SYS, 3.3 V, 5 V, GND. Measure with black on TP5.
- Every IC has pin 1 at top left in that view, except U1 (bottom right). Check pin 1 of every IC before each power-up.
- Vias are tented and never beep unless scraped. Burnt flux blocks the probe; clean with 91% to 99% isopropyl alcohol.
- Do not judge U3 with the bench supply clipped to TP3; the supply fights it.

## Rev 2 layout notes

- Put each regulator's input and output capacitors against its pins before routing anything else (U3's input capacitors are about 5 cm away; U4's input capacitor about 56 mm and output capacitors 34 mm to 37 mm), including a 0.1 µF right at U3 pin 1 (VINA).
- Put ground vias in U3's exposed pad straight to a solid ground plane.
- Keep vias out of fine-pitch pads (U3 pins 10 and 11).
- Widen SYS, BAT, and 5 V traces (currently 0.2 mm) and cut the via count on the SYS feed to U3.
- Add test points on EN_3V3 and both U3 switch nodes; leave a few test vias untented.
