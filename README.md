# Purrceptron

**ECE 445 Senior Design, Fall 2026, Team 34**
Megna Naidu, Neel Rajesh, Vinny Smith
TA: Denghan Xiong

Purrceptron is a low-cost, hand-sized robot cat that reacts to how it is touched and remembers how it has been treated. Eight copper tape pads behind a 3D-printed shell and a six-axis motion sensor let it tell apart a tap, a pet (a stroke along its back), a hold, and being picked up. It answers with animated eyes on a 16 × 8 LED matrix, synthesized cat sounds, a wagging tail, and short drives on two wheels. An ESP32-S3 tracks mood, energy, and attachment, saves them to flash with a CRC-16 check, and uses a battery-backed real-time clock to work out how they changed while the pet was off. It has no camera, microphone, or network connection.

![CAD render of the Purrceptron shell](docs/images/cad_front.png)

## High-level requirements

1. **Touch and handling.** Tell apart a tap, a pet, a hold, and being picked up in at least 18 of 20 trials each, with the first light or sound reaction within 100 ms of the start of a touch.
2. **Memory across power-off.** Save mood and energy at a button press or low battery, and after 30 min to 24 h off, restore them to within 5% of the values expected from the time off.
3. **Readable moods.** Show happy, neutral, and lonely moods that first-time observers identify correctly at least 80% of the time.

## System overview

![Block diagram](docs/images/block_diagram.png)

| Subsystem | Main parts | Owner |
|---|---|---|
| Power | BQ24074 charger, TPS63021 3.3 V buck-boost, TPS61023 5 V boost, LTC2955 pushbutton controller, 2500 mAh LiPo | Megna |
| Control | ESP32-S3-WROOM-1-N16, DS3231M real-time clock, firmware | Neel |
| Sensing | 8 copper tape pads on ESP32-S3 touch channels, LSM6DSO motion sensor | Neel |
| Expression | HT16K33 16 × 8 LED face (via PCA9306), MAX98357A amplifier and speaker, SG92R tail servo, DRV8833 and two N20 gearmotors with encoders | Neel (firmware), Vinny (mechanics) |
| Mechanical | Printed PLA shell and base, motor brackets, tail, PCB clips | Vinny |

Megna designed the power circuits and assembled the board, Neel drew the schematic, chose and ordered the parts, and wrote the firmware, and Vinny laid out the PCB and designed the shell and chassis. Megna and Neel brought up and tested the PCB together.

## Final status

The pet works as a companion on USB power: it classifies touch, reacts within 100 ms, keeps and restores its mood across power-off, and shows its state with 11 eye expressions, 14 synthesized sounds, the tail, and the wheels. Neither onboard converter regulated (three TPS63021 and two TPS61023 chips failed, traced to capacitor placement), so the demonstration ran with the 5 V rail fed from USB and the 3.3 V rail from a linear regulator on a breadboard.

![Functional test results](docs/images/test_results.png)

![What failed and why](docs/images/what_failed.png)

The planned fix for battery operation is an AP2112K-3.3 low-dropout regulator on a SOT-23 breakout for 3.3 V and an Adafruit MiniBoost (TPS61023 module) for 5 V. Layout changes for a second board revision are listed in [hardware/README.md](hardware/README.md).

## Repository layout

```
purrceptron/
├── README.md                  this file
├── notebooks/                 lab notebooks, one folder per team member
│   ├── megna/README.md
│   ├── neel/README.md
│   └── vinny/README.md
├── docs/                      proposal, design document, progress reports, final presentation, handout, final report
├── firmware/
│   ├── purrceptron/           final firmware (Arduino sketch)
│   └── tests/                 bring-up and test sketches
├── hardware/
│   ├── kicad/                 KiCad 8 project (six-sheet schematic and PCB)
│   └── purrceptron_schematic.pdf
└── mechanical/
    └── shell_v2.1/            shell and chassis CAD (STEP, STL, 3MF, CadQuery source) and build guide
```

## Building the firmware

Open `firmware/purrceptron/purrceptron.ino` in the Arduino IDE with the Espressif ESP32 core (2.x or 3.x). Board settings: **ESP32S3 Dev Module**, flash size 16 MB, PSRAM disabled, USB CDC On Boot enabled. Open the Serial Monitor at 115200 baud and type `?` for the command list. Details are in [firmware/README.md](firmware/README.md).
