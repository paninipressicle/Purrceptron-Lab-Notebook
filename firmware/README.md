# Firmware

`purrceptron/purrceptron.ino` is the final firmware.

## Build settings

- Arduino IDE with the Espressif ESP32 core 2.x or 3.x
- Board: **ESP32S3 Dev Module**
- Flash size 16 MB, PSRAM disabled, USB CDC On Boot enabled
- Serial Monitor at 115200 baud

If the port keeps connecting and dropping, the module is boot-looping: hold BOOT, tap RESET, release BOOT, then upload.

## Settings at the top of the sketch

| Setting | Default | Meaning |
|---|---|---|
| `ENABLE_TAIL` | `false` | Tail servo gets no pulses (set `true` once the tail's epoxy has cured) |
| `MOVE_POWER_PCT` | `100` | Wheel moves at full power; `0` uses speed control at `MOVE_SPEED_CMS` |
| `CUT_POWER_ON_OFF` | `true` | Power-off pulls PWR_KILL so the LTC2955 cuts the 3.3 V rail |
| `START_MUTED` | `false` | Start with the speaker muted (`q` toggles) |
| `volume` | `0.20` | Speaker volume (`+` and `-` change it) |

## Serial commands

| Key | Action |
|---|---|
| `?` | Command list |
| `s` | Status |
| `v` | Save now |
| `k` | Power button (same as SW1) |
| `1` `2` `3` | Make it happy, neutral, lonely (demo) |
| `r` | Erase the saved state |
| `c` | Corrupt the newest save (tests the fallback copy) |
| `t` | Self-test |
| `m` | Motor check |
| `d` | Drive test |
| `w` | Tail sweep |
| `f` | Step through the faces |
| `a` | Play the sounds |
| `o` | Face orientation (step `FACE_ORIENT` until the test letters read correctly) |
| `p` | Touch press lines on or off |
| `n` | Touch numbers for every pad |
| `z` | Recalibrate touch |
| `i` | Motion sensor readout on or off |
| `+` `-` | Volume |
| `q` | Mute on or off |
| `x` | Stop moving |
| `T` | Show the clock; `T2026-12-04 15:30:00` sets it |
| `e30` | Pretend the pet was off 30 minutes (any number of minutes up to a week) |
| `b` | Act out a backward pet |

## How it is organized

- Main loop: touch, gesture classifier, IMU, and wheel control every 10 ms; face every 50 ms; battery every 250 ms; mood model every second.
- Audio runs in its own task on the other core, fed by a four-entry sound queue, at 22.05 kHz over I2S.
- The first reaction (blink and soft sound) starts as soon as a pad crosses its threshold; the specific reaction follows once the touch is classified.
- State is a 10-byte block (mood, energy, attachment, save counter, RTC time, CRC-16) saved to NVS in two alternating slots.

## Test sketches (`tests/`)

| Sketch | Purpose |
|---|---|
| `pcb_power_test` | EN5 (`5`), KILL pulse (`k`), status (`?`); prints PWR_INT presses |
| `i2c_bringup` | I2C scan and WHO_AM_I check |
| `pcb_servo_test` | 1000, 1500, 2000 µs servo pulses |
| `meow_test` | Synthesized meows through the amplifier |
| `en5_pin_test` | Toggles the EN5 line |
| `servo_test` | Tail sweep on the assembled pet |
| `led_test` | LED face bring-up |
| `motor_spin` | Motor and encoder check in the shell |
