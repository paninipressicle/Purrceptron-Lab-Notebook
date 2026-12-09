// Purrceptron firmware (ECE 445)
//
//  - Touch: 8 copper pads read through the ESP32-S3's touch pins every 10 ms. Each pad learns its own baseline,
//    noise, drift and how much the cat's own wheels, tail and speaker disturb it, and ignores drift, electrical
//    noise on every pad at once, and a hand reaching over from the next pad. Every touch gets a blink and a soft
//    "mm" within 100 ms, then it is classified as a tap, pats,
//    a pet (a stroke from head to tail), a pet the wrong way, a hold or a hug, and the pet reacts to that.
//  - Motion sensor (LSM6DSO32), read at 100 Hz: tells when the pet is picked up and put down. Its wake-up
//    interrupt (INT1) stops the wheels the moment it's jolted or lifted.
//  - Feelings: mood, energy and attachment, 0 to 100. Each touch changes them by a limited amount, they drift
//    while it's left alone, and mood decides whether it shows happy, neutral or lonely.
//  - Expressions: eyes on the LED face, cat sounds, tail wags and small wheel movements, chosen from its mood,
//    energy and attachment, so the same touch gets a different reaction depending on how it has been treated.
//  - Memory: a 10-byte block (mood, energy, attachment, save counter, clock time, CRC-16) kept in two copies in
//    flash. At power-up it loads the newest good copy and applies Eq. 3 for the time it was off (DS3231M clock).
//    It saves when turned off, at low battery, after a big mood change, and every 10 minutes.
//  - SW1 turns it off (saving first) and back on. Battery: saves and turns off at 3.6 V.
//
// Serial Monitor at 115200 baud: one line per touch it recognizes, the three values after each change, picked
// up and put down, turning off and on, and a status line every 10 s. Send ? for the commands.

#include <Wire.h>
#include <Preferences.h>
#include <stdarg.h>
#include "esp_system.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"
#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include <ESP_I2S.h>
#else
#include <driver/i2s.h>
#endif

// ======================= pins (from the PCB) =======================
const int SERVO_PIN = 3;
const int I2S_BCLK = 15, I2S_LRCLK = 16, I2S_DOUT = 17;
const int AIN1 = 21, AIN2 = 47, BIN1 = 48, BIN2 = 38, NSLEEP = 45;
const int ENC_L_A = 39, ENC_L_B = 40, ENC_R_A = 41, ENC_R_B = 42;
const int SDA_PIN = 1, SCL_PIN = 2;
const int PWR_INT_PIN = 5, PWR_KILL_PIN = 6, VBAT_PIN = 4, EN5_PIN = 46, IMU_INT_PIN = 18;
const uint8_t FACE_ADDR = 0x70, IMU_ADDR = 0x6A, RTC_ADDR = 0x68;
const int NPADS = 8;
const int PAD_PIN[NPADS] = {7, 8, 9, 10, 11, 12, 13, 14};  // J4 pin n goes to GPIO 6 + n
const char* PAD_NAME[NPADS] = {"Head", "Back1", "Back2", "Back3", "Left side", "Right side", "Chest", "Belly"};

// ======================= settings to tune =======================
// Touch
// Smallest rise that counts as a touch, as a fraction of each pad's baseline (0.01 = 1%), in the order Head, Back1,
// Back2, Back3, Left side, Right side, Chest, Belly. Each pad also raises its own bar to suit its noise, so these
// are only floors: raise one if that pad still fires with nobody touching it, lower it if light touches are missed.
const float TOUCH_MIN_FRAC[NPADS] = {0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f};
const bool ACK_SOUND = true;            // soft "mm" the instant a touch starts
// Face and sound
int FACE_ORIENT = 0;                    // 0..15: use the "o" command until the left eye shows L and the right eye R
const uint8_t FACE_BRIGHT = 4;          // 0..15
float volume = 0.20f;                   // 0.05 to 0.60
const bool START_MUTED = false;         // true: starts silent. The q command turns the sound off and on.
volatile bool muted = START_MUTED;
// Tail servo
const bool ENABLE_TAIL = false;         // false: the servo gets no pulses at all and stays limp (the tail glue
                                        // is curing). Set true to wag again.
const int TAIL_CENTER_US = 1500;
const float TAIL_US_PER_DEG = 10.0f;
const int TAIL_MAX_DEG = 40;            // the shell clears 60 degrees each side
// Wheels
const bool ENABLE_MOVEMENT = true;      // small wheel movements as part of its expressions
int L_FWD = 1, R_FWD = -1;              // flip a sign if that wheel turns backward in the drive test (d)
const float WHEEL_D_MM = 32.0f;         // printed wheel with its O-ring
const float COUNTS_PER_REV = 441.0f;    // channel A edges only (SparkFun's 882 counts both channels)
const float TRACK_CM = 9.0f;            // distance between the two wheels, for turning in place
const int MOVE_POWER_PCT = 100;         // every wheel move runs at this power, because on 5 V these motors barely
                                        // turn below 100%. Set 0 to use speed control at MOVE_SPEED_CMS instead.
const float MOVE_SPEED_CMS = 10.0f;     // design: 5 to 20 cm/s (only with MOVE_POWER_PCT = 0)
const float MAX_FORWARD_CM = 10.0f;     // never more than this far forward from where it was turned on or set down
// Motion sensor
const float IMU_WAKE_G = 0.25f;         // INT1 fires when the acceleration moves this far from how it sat at rest
// Power
const bool CUT_POWER_ON_OFF = true;     // true: SW1 "off" saves, then pulls KILL low so the LTC2955 really cuts the
                                        // 3.3 V rail; the clock (on the battery) times how long it was off. false:
                                        // a soft off where the chip stays running (for a board without U3).
const float LOW_BATTERY_V = 3.6f;
const unsigned long STATUS_EVERY_MS = 10000;
// Feelings. Eq. 3 from the design: x(t) = x_rest + (x0 - x_rest) * exp(-t / tau)
const float MOOD_START = 50, ENERGY_START = 70, ATTACH_START = 20;    // first boot, or after the r command
// while off: applied at power-up over the time it was off, measured by the clock
const float MOOD_REST_OFF = 50, ENERGY_REST_OFF = 80, ATTACH_REST_OFF = 30;
const float MOOD_TAU_OFF_H = 3, ENERGY_TAU_OFF_H = 2, ATTACH_TAU_OFF_H = 48;
// while on: the same equation applied every second, so a pet that's left alone gets lonely
const float MOOD_REST_ON = 25, ENERGY_REST_ON = 55, ATTACH_REST_ON = 25;
const float MOOD_TAU_ON_MIN = 20, ENERGY_TAU_ON_MIN = 30, ATTACH_TAU_ON_MIN = 720;
const float HAPPY_AT = 65, LONELY_AT = 35;   // mood. It has to come back 5 points past these to switch back.
const float SLEEPY_BELOW = 20;               // energy
const float BONDED_AT = 60;                  // attachment

// ======================= types (declared before any function, for the Arduino IDE) =======================
struct Motor { int in1, ch1, in2, ch2; int* fwd; };
struct PadState {
  float r1, r2, filt, prev, base;  // last two raw readings, filtered reading, the one before, baseline
  float var, wvar;                 // noise this pad has learned: jitter and slow drift...
  float bvar[8];                   // ...and with each mix of its own wheels (1), tail (2) and speaker (4) running
  float margin, sig, peak;         // extra strictness from ignored drift, typical touch size, this touch's peak
  float hist[16], steep;           // the last 0.16 s of its rise, and the steepest recent climb: a finger lands,
                                   // drift creeps
  uint8_t hi, count, below;
  bool on;
  uint16_t nTouch, ignored;
  unsigned long downAt, upAt;
};
struct Seg { float l, r; };  // one wheel move: cm for each wheel, + is forward

enum Pad { HEAD, BACK1, BACK2, BACK3, LSIDE, RSIDE, CHEST, BELLY };
enum Area { A_HEAD, A_BACK, A_LEFT, A_RIGHT, A_CHEST, A_BELLY };
enum Feel { F_HAPPY, F_NEUTRAL, F_LONELY };
enum Sound : uint8_t { SND_MEOW, SND_PURR, SND_CHIRP, SND_MRRP, SND_SQUEAK, SND_TRILL, SND_GRUMBLE, SND_HISS,
                       SND_SADMEOW, SND_YAWN, SND_HELLO, SND_BYE, SND_ACK, SND_BEEP };
enum Expr { FX_OPEN, FX_BLINK, FX_HAPPY, FX_CONTENT, FX_LOOK_VL, FX_LOOK_VR, FX_SURPRISED, FX_ANNOYED, FX_HEART,
            FX_SAD, FX_SLEEPY, FX_GLYPH, FX_NONE };

// ======================= shared state =======================
float mood = MOOD_START, energy = ENERGY_START, attachment = ATTACH_START;
int feel = F_NEUTRAL;
bool sleepyShown = false;
bool petOn = true;                      // false while switched off with SW1
volatile long encL = 0, encR = 0;
volatile bool motionActive = false;
bool movementFault = false;
float netForwardCm = 0;
bool imuOk = false, pickedUp = false;
volatile bool imuIrqFlag = false;
volatile uint32_t imuIrqCount = 0;
PadState pads[NPADS];
bool sessOn = false, sessHold = false;
int pendPad = -1;
unsigned long lastTouchAt = 0, nextIdleAt = 0;
bool faceOk = false, faceHeld = false;
int faceDrawn = -1, faceExpr = FX_OPEN;
unsigned long faceUntil = 0, animAt = 0;
bool audioOk = false;
volatile bool audioBusy = false, audioAbort = false;
volatile int curSound = -1;
QueueHandle_t soundQ = NULL;
int wagSteps = 0;

// ======================= small helpers =======================
float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void say(const char* fmt, ...) {
  char buf[220];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  Serial.println(buf);
}

bool stopRequested() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'x' || c == 'X') return true;
  }
  return false;
}

bool countdown(int seconds) {
  for (int s = seconds; s > 0; s--) {
    say("  %d...", s);
    unsigned long t0 = millis();
    while (millis() - t0 < 1000) {
      if (stopRequested()) { say("  cancelled"); return false; }
      delay(10);
    }
  }
  return true;
}

bool i2cWrite8(uint8_t addr, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

bool i2cRead(uint8_t addr, uint8_t reg, uint8_t* buf, int n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, n) != n) return false;
  for (int i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// ======================= PWM =======================
const int CH_SERVO = 0, CH_AIN1 = 2, CH_AIN2 = 3, CH_BIN1 = 4, CH_BIN2 = 5;  // used on the 2.x core only
const int MOTOR_BITS = 10, MOTOR_FULL = 1 << MOTOR_BITS;                      // MOTOR_FULL = output held on

void pwmAttach(int pin, int ch, int freq, int bits) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(pin, freq, bits);
#else
  ledcSetup(ch, freq, bits);
  ledcAttachPin(pin, ch);
#endif
}
void pwmWrite(int pin, int ch, uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

// ======================= wheels: encoders and motor driver =======================
void IRAM_ATTR isrL() {
  uint32_t in = REG_READ(GPIO_IN1_REG);
  encL += (((in >> (ENC_L_A - 32)) & 1) == ((in >> (ENC_L_B - 32)) & 1)) ? 1 : -1;
}
void IRAM_ATTR isrR() {
  uint32_t in = REG_READ(GPIO_IN1_REG);
  encR += (((in >> (ENC_R_A - 32)) & 1) == ((in >> (ENC_R_B - 32)) & 1)) ? 1 : -1;
}
const float COUNTS_PER_CM = COUNTS_PER_REV / (PI * WHEEL_D_MM / 10.0f);

Motor motL = {AIN1, CH_AIN1, AIN2, CH_AIN2, &L_FWD};
Motor motR = {BIN1, CH_BIN1, BIN2, CH_BIN2, &R_FWD};

// Slow decay: one input stays high and the other is pulsed, so the motor brakes between pulses instead of
// coasting. With coasting, these small motors lose most of each pulse and barely move.
void motorRaw(Motor& m, int duty) {  // -MOTOR_FULL..MOTOR_FULL, 0 = coast
  if (duty > MOTOR_FULL) duty = MOTOR_FULL;
  if (duty < -MOTOR_FULL) duty = -MOTOR_FULL;
  if (duty == 0) {
    pwmWrite(m.in1, m.ch1, 0);
    pwmWrite(m.in2, m.ch2, 0);
  } else if (duty > 0) {
    pwmWrite(m.in1, m.ch1, MOTOR_FULL);
    pwmWrite(m.in2, m.ch2, MOTOR_FULL - duty);
  } else {
    pwmWrite(m.in1, m.ch1, MOTOR_FULL + duty);
    pwmWrite(m.in2, m.ch2, MOTOR_FULL);
  }
}
void motorDrive(Motor& m, int duty) { motorRaw(m, duty * *m.fwd); }
void motorBrakeOne(Motor& m) {
  pwmWrite(m.in1, m.ch1, MOTOR_FULL);
  pwmWrite(m.in2, m.ch2, MOTOR_FULL);
}
void motorsBrake() {
  motorBrakeOne(motL);
  motorBrakeOne(motR);
}
void motorsOff() {
  motorRaw(motL, 0);
  motorRaw(motR, 0);
  digitalWrite(NSLEEP, LOW);
}

// ======================= tail servo =======================
int wagHalfMs = 150, wagAmpUs = 250;
bool wagSide = false;
unsigned long wagAt = 0;

void servoUs(int us) {
  if (!ENABLE_TAIL) return;  // tail off: never send a pulse
  pwmWrite(SERVO_PIN, CH_SERVO, (uint32_t)us * 16383UL / 20000UL);
}
void servoOff() { pwmWrite(SERVO_PIN, CH_SERVO, 0); }  // no pulses: the servo relaxes

// Wags side to side `times` times. Interlock from the design: the tail never moves while the wheels do.
void wag(int times, int halfMs, int ampDeg) {
  if (!ENABLE_TAIL || times <= 0 || motionActive) return;
  ampDeg = constrain(ampDeg, 5, TAIL_MAX_DEG);
  wagSteps = times * 2 + 1;
  wagHalfMs = halfMs;
  wagAmpUs = (int)(ampDeg * TAIL_US_PER_DEG);
  wagAt = 0;
}
bool tailBusy() { return wagSteps > 0; }
void tailUpdate() {
  if (wagSteps <= 0 || motionActive || millis() - wagAt < (unsigned long)wagHalfMs) return;
  wagAt = millis();
  if (--wagSteps == 0) { servoUs(TAIL_CENTER_US); return; }
  wagSide = !wagSide;
  servoUs(TAIL_CENTER_US + (wagSide ? wagAmpUs : -wagAmpUs));
}
void tailSweep() {  // blocking: full range and back to center
  if (!ENABLE_TAIL) { say("  tail is off (ENABLE_TAIL = false), skipped"); return; }
  int a = (int)(TAIL_MAX_DEG * TAIL_US_PER_DEG);
  for (int us = TAIL_CENTER_US; us <= TAIL_CENTER_US + a; us += 10) { servoUs(us); delay(8); }
  for (int us = TAIL_CENTER_US + a; us >= TAIL_CENTER_US - a; us -= 10) { servoUs(us); delay(8); }
  for (int us = TAIL_CENTER_US - a; us <= TAIL_CENTER_US; us += 10) { servoUs(us); delay(8); }
}

// ======================= sound (MAX98357A) =======================
const int SAMPLE_RATE = 22050, CHUNK = 256;
const char* SOUND_NAME[] = {"meow", "purr", "chirp", "mrrp", "squeak", "trill", "grumble", "hiss",
                            "sad meow", "yawn", "hello", "goodbye", "mm", "beep"};

#if ESP_ARDUINO_VERSION_MAJOR >= 3
I2SClass i2s;
bool audioBegin() {
  i2s.setPins(I2S_BCLK, I2S_LRCLK, I2S_DOUT);
  return i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
}
void audioWrite(int16_t* buf, int frames) { i2s.write((uint8_t*)buf, frames * 4); }
#else
bool audioBegin() {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = SAMPLE_RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8;
  cfg.dma_buf_len = 256;
  cfg.tx_desc_auto_clear = true;
  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = I2S_BCLK;
  pins.ws_io_num = I2S_LRCLK;
  pins.data_out_num = I2S_DOUT;
  pins.data_in_num = I2S_PIN_NO_CHANGE;
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL) != ESP_OK) return false;
  return i2s_set_pin(I2S_NUM_0, &pins) == ESP_OK;
}
void audioWrite(int16_t* buf, int frames) {
  size_t written;
  i2s_write(I2S_NUM_0, buf, frames * 4, &written, portMAX_DELAY);
}
#endif

// Everything from here to audioTask runs in the audio task.
static int16_t abuf[2 * CHUNK];
static int an = 0;
static float ph = 0;
void emit(float s) {
  if (s > 1.0f) s = 1.0f;
  if (s < -1.0f) s = -1.0f;
  int16_t v = muted ? 0 : (int16_t)(s * volume * 32767);  // muted: same timing, silent samples
  abuf[2 * an] = v;
  abuf[2 * an + 1] = v;
  if (++an == CHUNK) { audioWrite(abuf, CHUNK); an = 0; }
}
void audioFlush() {
  if (an) { audioWrite(abuf, an); an = 0; }
  for (int k = 0; k < 2 * CHUNK; k++) abuf[k] = 0;
  for (int k = 0; k < 4; k++) audioWrite(abuf, CHUNK);
}
float osc(float f) {
  ph += 2 * PI * f / SAMPLE_RATE;
  if (ph > 2 * PI) ph -= 2 * PI;
  return ph;
}
// a glide from f0 to f1 with an optional trill (fast wobble in loudness)
void sndTone(float f0, float f1, float dur, float trillHz, float amp) {
  int n = (int)(dur * SAMPLE_RATE);
  for (int i = 0; i < n; i++) {
    if (audioAbort) return;
    float t = (float)i / SAMPLE_RATE, u = t / dur;
    float p = osc(f0 + (f1 - f0) * u);
    float env = fminf(1.0f, t / 0.01f) * fminf(1.0f, (dur - t) / 0.03f);
    float am = trillHz > 0 ? 0.6f + 0.4f * sinf(2 * PI * trillHz * t) : 1.0f;
    emit((sinf(p) + 0.4f * sinf(2 * p) + 0.2f * sinf(3 * p)) / 1.6f * env * am * amp);
  }
}
// pitch rises then falls, bright "mee" turning into a dark "ow"
void sndMeow(float dur) {
  int n = (int)(dur * SAMPLE_RATE);
  for (int i = 0; i < n; i++) {
    if (audioAbort) return;
    float t = (float)i / SAMPLE_RATE, u = t / dur;
    float f0 = (u < 0.3f) ? 480.0f + 300.0f * (u / 0.3f) : 780.0f - 360.0f * ((u - 0.3f) / 0.7f);
    float p = osc(f0 * (1.0f + 0.015f * sinf(2 * PI * 6.0f * t)));
    float b = 1.0f - u;
    float s = sinf(p) + (0.5f + 0.2f * b) * sinf(2 * p) + (0.25f + 0.3f * b) * sinf(3 * p)
            + (0.1f + 0.25f * b) * sinf(4 * p) + 0.15f * b * sinf(5 * p);
    float env = fminf(1.0f, t / 0.05f) * fminf(1.0f, (dur - t) / 0.2f);
    emit(s / 2.8f * env);
  }
}
// lower, longer and falling: the lonely call
void sndMeowSad(float dur) {
  int n = (int)(dur * SAMPLE_RATE);
  for (int i = 0; i < n; i++) {
    if (audioAbort) return;
    float t = (float)i / SAMPLE_RATE, u = t / dur;
    float f0 = (u < 0.2f) ? 430.0f + 170.0f * (u / 0.2f) : 600.0f - 290.0f * ((u - 0.2f) / 0.8f);
    float p = osc(f0 * (1.0f + 0.025f * sinf(2 * PI * 4.5f * t)));
    float b = 1.0f - u;
    float s = sinf(p) + (0.45f + 0.2f * b) * sinf(2 * p) + (0.2f + 0.25f * b) * sinf(3 * p) + 0.1f * b * sinf(4 * p);
    float env = fminf(1.0f, t / 0.08f) * fminf(1.0f, (dur - t) / 0.35f);
    emit(s / 2.2f * env * 0.8f);
  }
}
// filtered noise pulsing about 26 times a second
void sndPurr(float dur) {
  uint32_t seed = 12345;
  float lp1 = 0, lp2 = 0;
  int n = (int)(dur * SAMPLE_RATE);
  for (int i = 0; i < n; i++) {
    if (audioAbort) return;
    float t = (float)i / SAMPLE_RATE;
    seed = seed * 1664525u + 1013904223u;
    float w = (float)((seed >> 9) & 0xFFFF) / 32768.0f - 1.0f;
    lp1 += 0.12f * (w - lp1);
    lp2 += 0.12f * (lp1 - lp2);
    float pulse = 0.5f - 0.5f * cosf(2 * PI * 26.0f * t);
    float env = fminf(1.0f, t / 0.15f) * fminf(1.0f, (dur - t) / 0.25f);
    emit(lp2 * 3.0f * pulse * pulse * env);
  }
}
// bright filtered noise that fades out
void sndHiss(float dur) {
  uint32_t seed = 777;
  float lp = 0;
  int n = (int)(dur * SAMPLE_RATE);
  for (int i = 0; i < n; i++) {
    if (audioAbort) return;
    float t = (float)i / SAMPLE_RATE;
    seed = seed * 1664525u + 1013904223u;
    float w = (float)((seed >> 9) & 0xFFFF) / 32768.0f - 1.0f;
    lp += 0.25f * (w - lp);
    float env = fminf(1.0f, t / 0.02f) * (1.0f - t / dur);
    emit((w - lp) * 0.9f * env);
  }
}
void audioTask(void*) {
  uint8_t s;
  for (;;) {
    if (xQueueReceive(soundQ, &s, portMAX_DELAY) != pdTRUE) continue;
    audioBusy = true;
    audioAbort = false;
    curSound = s;
    switch (s) {
      case SND_MEOW: sndMeow(0.6f); break;
      case SND_PURR: sndPurr(1.6f); break;
      case SND_CHIRP: sndTone(700, 1150, 0.16f, 30, 1.0f); break;
      case SND_MRRP: sndTone(480, 680, 0.12f, 28, 1.0f); sndTone(680, 560, 0.14f, 0, 1.0f); break;
      case SND_SQUEAK: sndTone(1300, 1900, 0.09f, 0, 1.0f); break;
      case SND_TRILL: sndTone(620, 980, 0.11f, 34, 1.0f); sndTone(720, 1150, 0.13f, 34, 1.0f); break;
      case SND_GRUMBLE: sndTone(380, 250, 0.45f, 16, 1.0f); break;
      case SND_HISS: sndHiss(0.5f); break;
      case SND_SADMEOW: sndMeowSad(0.9f); break;
      case SND_YAWN: sndTone(520, 240, 0.8f, 0, 0.5f); break;
      case SND_HELLO: sndTone(500, 900, 0.12f, 0, 1.0f); sndTone(700, 1200, 0.14f, 0, 1.0f); break;
      case SND_BYE: sndTone(900, 500, 0.2f, 0, 1.0f); sndTone(600, 300, 0.35f, 0, 1.0f); break;
      case SND_ACK: sndTone(380, 440, 0.06f, 0, 0.4f); break;
      default: sndTone(880, 880, 0.08f, 0, 1.0f); break;
    }
    audioFlush();
    curSound = -1;
    if (uxQueueMessagesWaiting(soundQ) == 0) audioBusy = false;
  }
}
void playSound(uint8_t s) {
  if (audioOk && xQueueSend(soundQ, &s, 0) == pdTRUE) audioBusy = true;
}
void stopSound() {
  if (!audioOk) return;
  audioAbort = true;
  xQueueReset(soundQ);
}
void playNow(uint8_t s) {  // cuts whatever is playing
  stopSound();
  playSound(s);
}
bool audioIdle() { return !audioOk || (!audioBusy && uxQueueMessagesWaiting(soundQ) == 0); }
void waitAudio() {
  if (!audioOk) return;
  delay(30);
  unsigned long t0 = millis();
  while ((audioBusy || uxQueueMessagesWaiting(soundQ)) && millis() - t0 < 3000) delay(10);
}

// ======================= face (HT16K33, 16x8) =======================
uint16_t fb[8];
const uint8_t EYE_OPEN[8] = {0x3C, 0x7E, 0xFF, 0xE7, 0xE7, 0xFF, 0x7E, 0x3C};
const uint8_t EYE_BLINK[8] = {0x00, 0x00, 0x00, 0x00, 0x7E, 0x3C, 0x00, 0x00};
const uint8_t EYE_HAPPY[8] = {0x00, 0x00, 0x18, 0x3C, 0x66, 0xC3, 0x81, 0x00};
const uint8_t EYE_CONTENT[8] = {0x00, 0x00, 0x81, 0xC3, 0x7E, 0x3C, 0x00, 0x00};
const uint8_t EYE_LOOK_VL[8] = {0x3C, 0x7E, 0xFF, 0x9F, 0x9F, 0xFF, 0x7E, 0x3C};  // pupils to the viewer's left
const uint8_t EYE_LOOK_VR[8] = {0x3C, 0x7E, 0xFF, 0xF9, 0xF9, 0xFF, 0x7E, 0x3C};  // pupils to the viewer's right
const uint8_t EYE_SURPRISED[8] = {0x3C, 0x42, 0x81, 0x99, 0x99, 0x81, 0x42, 0x3C};
const uint8_t EYE_ANNOYED[8] = {0x00, 0x60, 0xF8, 0xE6, 0xE7, 0xFF, 0x7E, 0x3C};  // lid low at the inner corner
const uint8_t EYE_HEART[8] = {0x66, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C, 0x18, 0x00};
const uint8_t EYE_SAD[8] = {0x00, 0x06, 0x1F, 0x67, 0xE7, 0xFF, 0x7E, 0x3C};      // lid low at the outer corner
const uint8_t EYE_SLEEPY[8] = {0x00, 0x00, 0x00, 0x00, 0xFF, 0xE7, 0x7E, 0x3C};   // heavy lids
const uint8_t GLYPH_L[8] = {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00};
const uint8_t GLYPH_R[8] = {0x7C, 0x66, 0x66, 0x7C, 0x6C, 0x66, 0x66, 0x00};
const char* EXPR_NAME[] = {"open", "blink", "happy", "content", "look left", "look right", "surprised",
                           "annoyed", "hearts", "sad", "sleepy", "L R test", "off"};

bool faceCmd(uint8_t c) {
  Wire.beginTransmission(FACE_ADDR);
  Wire.write(c);
  return Wire.endTransmission() == 0;
}
// Draws an 8x8 bitmap (row 0 at the top, bit 7 on the left) into eye 0 (viewer's left) or eye 1. Bitmaps are
// drawn for the left eye; `mirror` flips them for the right eye so slanted lids point the right way.
void putEye(int eye, const uint8_t* bmp, bool mirror) {
  int phys = eye ^ ((FACE_ORIENT >> 3) & 1);
  int t = FACE_ORIENT & 7;
  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 8; c++) {
      if (!(bmp[r] & (0x80 >> c))) continue;
      int rr = r, cc = mirror ? 7 - c : c;
      if (t & 1) { int tmp = rr; rr = cc; cc = tmp; }
      if (t & 2) cc = 7 - cc;
      if (t & 4) rr = 7 - rr;
      fb[rr] |= (uint16_t)(1u << (cc + 8 * phys));
    }
  }
}
void faceShow(int e) {
  if (!faceOk) return;
  for (int i = 0; i < 8; i++) fb[i] = 0;
  static const uint8_t* const bm[] = {EYE_OPEN, EYE_BLINK, EYE_HAPPY, EYE_CONTENT, EYE_LOOK_VL, EYE_LOOK_VR,
                                      EYE_SURPRISED, EYE_ANNOYED, EYE_HEART, EYE_SAD, EYE_SLEEPY};
  if (e == FX_GLYPH) {
    putEye(0, GLYPH_L, false);
    putEye(1, GLYPH_R, false);
  } else if (e >= 0 && e < FX_GLYPH) {
    bool slanted = e == FX_ANNOYED || e == FX_SAD;
    putEye(0, bm[e], false);
    putEye(1, bm[e], slanted);
  }
  Wire.beginTransmission(FACE_ADDR);
  Wire.write((uint8_t)0x00);
  for (int i = 0; i < 8; i++) {
    Wire.write((uint8_t)(fb[i] & 0xFF));
    Wire.write((uint8_t)(fb[i] >> 8));
  }
  Wire.endTransmission();
}
void faceInit() {
  faceOk = faceCmd(0x21) && faceCmd(0x81) && faceCmd(0xE0 | FACE_BRIGHT);  // oscillator on, display on, brightness
  faceDrawn = -1;
}
void faceDisplay(bool on) { faceCmd(on ? 0x81 : 0x80); }

void drawFace(int e) {
  if (e == faceDrawn) return;
  faceShow(e);
  faceDrawn = e;
}
// A reaction's face: shown for ms, or until releaseFace() when ms is 0 (used while a hand is resting on it).
void setExpr(int e, unsigned long ms) {
  faceExpr = e;
  faceHeld = ms == 0;
  faceUntil = ms ? millis() + ms : 0;
  drawFace(e);
}
void releaseFace() {
  faceHeld = false;
  faceUntil = 0;
  animAt = 0;
}
bool faceIdle() { return !faceHeld && faceUntil == 0; }

int baseFace() {
  if (feel == F_LONELY) return FX_SAD;
  if (energy < SLEEPY_BELOW) return FX_SLEEPY;
  return FX_OPEN;
}
// The resting face shows how it feels: happy keeps squinting with joy, neutral glances around, lonely has sad
// eyes and slow blinks, and a tired pet gets heavy lids. It blinks more often when it has more energy.
int animStep = 0;
void faceTick() {
  unsigned long now = millis();
  if (faceHeld) return;
  if (faceUntil) {
    if ((long)(now - faceUntil) < 0) return;
    faceUntil = 0;
    animAt = 0;
  }
  if (animAt && (long)(now - animAt) < 0) return;
  int base = baseFace();
  bool slow = feel == F_LONELY || energy < SLEEPY_BELOW;
  if (animAt == 0 || animStep != 0) {  // back to the resting face until the next blink or glance
    drawFace(base);
    animStep = 0;
    animAt = now + (unsigned long)random(1500, 3500) * (slow ? 2 : 1) * (unsigned long)(150 - (int)energy) / 100;
    return;
  }
  animStep = 1;
  long r = random(100);
  if (feel == F_HAPPY && base == FX_OPEN && r < 50) { drawFace(FX_HAPPY); animAt = now + random(1200, 2600); }
  else if (feel == F_NEUTRAL && base == FX_OPEN && r < 25) { drawFace(r < 12 ? FX_LOOK_VL : FX_LOOK_VR); animAt = now + random(600, 1300); }
  else { drawFace(FX_BLINK); animAt = now + (slow ? 350 : 130); }
}

// ======================= feelings: mood, energy, attachment =======================
const char* FEEL_NAME[] = {"happy", "neutral", "lonely"};
bool isSleepy() { return energy < SLEEPY_BELOW; }
bool isBonded() { return attachment >= BONDED_AT; }

int feelFor(float m, int cur) {
  if (m >= HAPPY_AT) return F_HAPPY;
  if (m <= LONELY_AT) return F_LONELY;
  if (cur == F_HAPPY && m >= HAPPY_AT - 5) return F_HAPPY;
  if (cur == F_LONELY && m <= LONELY_AT + 5) return F_LONELY;
  return F_NEUTRAL;
}
void updateFeel() {
  int f = feelFor(mood, feel);
  bool s = isSleepy();
  if (f == feel && s == sleepyShown) return;
  bool changed = f != feel;
  feel = f;
  sleepyShown = s;
  if (changed) say("Feeling %s now", FEEL_NAME[feel]);
  else say(s ? "Getting sleepy (energy %d)" : "Awake again (energy %d)", (int)lroundf(energy));
  animAt = 0;                         // show the new resting face right away...
  nextIdleAt = millis() + 3000;       // ...and its idle behavior soon
}
void printValues(float m0, float e0, float a0) {
  say("  mood %d (%+.1f)  energy %d (%+.1f)  attachment %d (%+.1f)", (int)lroundf(mood), mood - m0,
      (int)lroundf(energy), energy - e0, (int)lroundf(attachment), attachment - a0);
}
// One interaction's effect, limited so no single touch swings the pet far (design: a limited change per event).
// Affection counts for more when it's attached to you, and a bonded pet shrugs off rough handling.
void nudge(float dm, float de, float da) {
  float k = attachment / 100.0f;
  dm *= dm > 0 ? 0.6f + 0.8f * k : 1.4f - 0.8f * k;
  if (dm > 0 && feel == F_LONELY) dm += 3;  // a lonely pet perks up when someone finally comes
  mood = clampf(mood + clampf(dm, -8, 8), 0, 100);
  energy = clampf(energy + clampf(de, -8, 8), 0, 100);
  attachment = clampf(attachment + clampf(da, -3, 3), 0, 100);
}
void showChange(float m0, float e0, float a0) {
  printValues(m0, e0, a0);
  updateFeel();
}
float eq3(float x0, float rest, float tauS, float t) { return rest + (x0 - rest) * expf(-t / tauS); }
// Eq. 3 over one short step while it's on: each value drifts toward where it settles when left alone.
void feelingsTick(float dt) {
  mood = eq3(mood, MOOD_REST_ON, MOOD_TAU_ON_MIN * 60, dt);
  energy = eq3(energy, ENERGY_REST_ON, ENERGY_TAU_ON_MIN * 60, dt);
  attachment = eq3(attachment, ATTACH_REST_ON, ATTACH_TAU_ON_MIN * 60, dt);
  updateFeel();
}

// ======================= clock (DS3231M) =======================
bool rtcOk = false, rtcTrusted = false;  // trusted: it hasn't stopped since it was set
uint32_t bootUnix = 0;                   // stand-in clock when there's no RTC

uint8_t fromBcd(uint8_t v) { return (uint8_t)((v >> 4) * 10 + (v & 0x0F)); }
uint8_t toBcd(int v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }
long daysFromCivil(int y, int m, int d) {  // days since 1970-01-01
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  long yoe = y - era * 400;
  long doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
void civilFromDays(long z, int& y, int& m, int& d) {
  z += 719468;
  long era = (z >= 0 ? z : z - 146096) / 146097;
  long doe = z - era * 146097;
  long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  long mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1);
  m = (int)(mp < 10 ? mp + 3 : mp - 9);
  y = (int)(yoe + era * 400 + (m <= 2));
}
bool rtcGet(uint32_t& t) {
  uint8_t r[7];
  if (!i2cRead(RTC_ADDR, 0x00, r, 7)) return false;
  int sec = fromBcd(r[0] & 0x7F), mn = fromBcd(r[1] & 0x7F), hr;
  if (r[2] & 0x40) { hr = fromBcd(r[2] & 0x1F) % 12; if (r[2] & 0x20) hr += 12; }  // 12-hour mode
  else hr = fromBcd(r[2] & 0x3F);
  int day = fromBcd(r[4] & 0x3F), mon = fromBcd(r[5] & 0x1F), yr = 2000 + fromBcd(r[6]) + ((r[5] & 0x80) ? 100 : 0);
  if (mon < 1 || mon > 12 || day < 1 || day > 31 || hr > 23 || mn > 59 || sec > 59) return false;
  t = (uint32_t)(daysFromCivil(yr, mon, day) * 86400L + hr * 3600L + mn * 60L + sec);
  return true;
}
bool rtcSet(uint32_t t) {
  long days = t / 86400;
  long s = t % 86400;
  int y, m, d;
  civilFromDays(days, y, m, d);
  uint8_t b[8] = {0x00, toBcd(s % 60), toBcd((s / 60) % 60), toBcd(s / 3600), (uint8_t)((days + 4) % 7 + 1),
                  toBcd(d), (uint8_t)(toBcd(m) | (y >= 2100 ? 0x80 : 0)), toBcd(y % 100)};
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(b, 8);
  return Wire.endTransmission() == 0;
}
uint32_t buildTime() {  // when this sketch was compiled, used to restart a clock that stopped
  const char* months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4] = {__DATE__[0], __DATE__[1], __DATE__[2], 0};
  const char* p = strstr(months, mon);
  int m = p ? (int)(p - months) / 3 + 1 : 1;
  int d = atoi(__DATE__ + 4), y = atoi(__DATE__ + 7);
  int hh = atoi(__TIME__), mm = atoi(__TIME__ + 3), ss = atoi(__TIME__ + 6);
  return (uint32_t)(daysFromCivil(y, m, d) * 86400L + hh * 3600L + mm * 60L + ss);
}
uint32_t clockNow() {
  uint32_t t;
  if (rtcOk && rtcGet(t)) return t;
  return bootUnix + millis() / 1000;
}
void fmtClock(uint32_t t, char* out, int n) {
  int y, m, d;
  civilFromDays((long)(t / 86400), y, m, d);
  long s = t % 86400;
  snprintf(out, n, "%04d-%02d-%02d %02ld:%02ld:%02ld", y, m, d, s / 3600, (s / 60) % 60, s % 60);
}
void fmtDuration(uint32_t s, char* out, int n) {
  if (s >= 3600) snprintf(out, n, "%lu h %lu min", (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60));
  else if (s >= 60) snprintf(out, n, "%lu min %lu s", (unsigned long)(s / 60), (unsigned long)(s % 60));
  else snprintf(out, n, "%lu s", (unsigned long)s);
}
// The DS3231M's stop flag (OSF) means it lost power at some point, so time measured across that is wrong.
void rtcCheck(bool announce) {
  uint8_t st = 0;
  rtcOk = i2cRead(RTC_ADDR, 0x0F, &st, 1);
  if (!rtcOk) {
    rtcTrusted = false;
    if (announce) say("Clock (DS3231M): not found, so the time off can't be measured");
    return;
  }
  uint32_t t;
  rtcTrusted = !(st & 0x80) && rtcGet(t);
  if (!rtcTrusted) {
    rtcSet(buildTime());
    i2cWrite8(RTC_ADDR, 0x0F, (uint8_t)(st & ~0x88));  // clear the stop flag, 32 kHz output off
  }
  if (announce) {
    char d[24];
    fmtClock(clockNow(), d, sizeof(d));
    say("Clock (DS3231M): %s%s", d, rtcTrusted ? "" : " (it had stopped: set to the build time)");
  }
}

// Set the clock by hand: "YYYY-MM-DD HH:MM:SS". It then counts as trusted, so time off is measured from it.
bool rtcSetByHand(const char* txt) {
  int y, mo, d, h, mi, se;
  if (sscanf(txt, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &se) != 6 || y < 2000 || y > 2099 || mo < 1 ||
      mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 59) return false;
  uint32_t t = (uint32_t)(daysFromCivil(y, mo, d) * 86400L + h * 3600L + mi * 60L + se);
  if (rtcOk) {
    if (!rtcSet(t)) return false;
    uint8_t st = 0;
    if (i2cRead(RTC_ADDR, 0x0F, &st, 1)) i2cWrite8(RTC_ADDR, 0x0F, (uint8_t)(st & ~0x88));  // clear the stop flag
    rtcTrusted = true;
  } else {
    bootUnix = t - millis() / 1000;  // no clock chip: keep time from here while it's on
  }
  return true;
}

// ======================= memory: save and restore =======================
// Block (design): byte 0 mood, 1 energy, 2 attachment, 3 save counter (the reserved byte), 4-7 clock time,
// 8-9 CRC-16 of bytes 0-7. Saves alternate between two copies, so if the newest copy is bad (power lost while
// writing), the one before it is still there.
Preferences prefs;
bool prefsOk = false;
uint8_t saveSeq = 0;
float savedMood = -1, savedEnergy = -1, savedAttach = -1;
unsigned long lastSaveMs = 0;
const char* SLOT_KEY[2] = {"s0", "s1"};

uint16_t crc16(const uint8_t* d, int n) {  // CRC-16/CCITT-FALSE
  uint16_t c = 0xFFFF;
  for (int i = 0; i < n; i++) {
    c ^= (uint16_t)(d[i] << 8);
    for (int b = 0; b < 8; b++) c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
  }
  return c;
}
bool blockOk(const uint8_t* b) {
  uint16_t c = crc16(b, 8);
  return b[8] == (c & 0xFF) && b[9] == (c >> 8) && b[0] <= 100 && b[1] <= 100 && b[2] <= 100;
}
uint32_t blockTime(const uint8_t* b) {
  return (uint32_t)b[4] | ((uint32_t)b[5] << 8) | ((uint32_t)b[6] << 16) | ((uint32_t)b[7] << 24);
}
// The newest copy that passes its CRC (by the save counter), or -1. oneBad: a copy was there but failed.
int loadNewest(uint8_t* out, bool* oneBad) {
  uint8_t b[2][10];
  int good = -1;
  *oneBad = false;
  for (int i = 0; i < 2; i++) {
    int got = prefsOk ? (int)prefs.getBytes(SLOT_KEY[i], b[i], 10) : 0;
    bool ok = got == 10 && blockOk(b[i]);
    if (got == 10 && !ok) *oneBad = true;
    if (ok && (good < 0 || (int8_t)(b[i][3] - b[good][3]) > 0)) good = i;
  }
  if (good >= 0) {
    memcpy(out, b[good], 10);
    saveSeq = b[good][3];
  }
  return good;
}
bool saveState(const char* why) {
  if (!prefsOk) return false;
  unsigned long t0 = millis();
  uint8_t b[10];
  uint32_t ts = clockNow();
  b[0] = (uint8_t)lroundf(mood);
  b[1] = (uint8_t)lroundf(energy);
  b[2] = (uint8_t)lroundf(attachment);
  b[3] = ++saveSeq;
  for (int i = 0; i < 4; i++) b[4 + i] = (uint8_t)(ts >> (8 * i));
  uint16_t c = crc16(b, 8);
  b[8] = (uint8_t)(c & 0xFF);
  b[9] = (uint8_t)(c >> 8);
  bool ok = prefs.putBytes(SLOT_KEY[saveSeq & 1], b, 10) == 10;
  unsigned long dt = millis() - t0;
  if (ok) {
    savedMood = b[0];
    savedEnergy = b[1];
    savedAttach = b[2];
  }
  lastSaveMs = millis();
  say("Saved (%s) in %lu ms: mood %d, energy %d, attachment %d%s", why, dt, b[0], b[1], b[2], ok ? "" : "  FAILED");
  return ok;
}
// Power-up: load the newest good copy, then Eq. 3 over the time it was off.
void restoreState() {
  uint8_t b[10];
  bool oneBad;
  int slot = loadNewest(b, &oneBad);
  if (oneBad) say(slot >= 0 ? "Memory: one saved copy failed its CRC check and was skipped; using the other copy"
                            : "Memory: the saved copy failed its CRC check");
  if (slot < 0) {
    mood = MOOD_START;
    energy = ENERGY_START;
    attachment = ATTACH_START;
    say("Memory: nothing saved yet, starting fresh: mood %d, energy %d, attachment %d", (int)mood, (int)energy, (int)attachment);
    return;
  }
  float m0 = b[0], e0 = b[1], a0 = b[2];
  uint32_t ts = blockTime(b), now = 0;
  if (rtcOk && rtcTrusted && !rtcGet(now)) now = 0;
  else if (!rtcOk && rtcTrusted) now = clockNow();
  if (!rtcTrusted || !now) {  // design: unknown time off, so fall back to the defaults
    mood = MOOD_START;
    energy = ENERGY_START;
    attachment = a0;  // attachment changes over days, so the saved value is still close
    say("Memory: the clock lost time, so the time off is unknown. Mood and energy start fresh (%d, %d); attachment %d is kept.",
        (int)mood, (int)energy, (int)attachment);
    return;
  }
  uint32_t off = now >= ts ? now - ts : 0;
  mood = eq3(m0, MOOD_REST_OFF, MOOD_TAU_OFF_H * 3600, (float)off);
  energy = eq3(e0, ENERGY_REST_OFF, ENERGY_TAU_OFF_H * 3600, (float)off);
  attachment = eq3(a0, ATTACH_REST_OFF, ATTACH_TAU_OFF_H * 3600, (float)off);
  char d[24];
  fmtDuration(off, d, sizeof(d));
  say("Memory: off for %s. Eq. 3: mood %d -> %.1f, energy %d -> %.1f, attachment %d -> %.1f",
      d, b[0], mood, b[1], energy, b[2], attachment);
}
// Design: save after a big mood change (rate limited) and otherwise at most every 10 minutes.
void checkpointTick() {
  if (savedMood < 0) return;
  unsigned long now = millis();
  bool big = fabsf(mood - savedMood) >= 20 || fabsf(attachment - savedAttach) >= 8;
  bool moved = fabsf(mood - savedMood) >= 1 || fabsf(energy - savedEnergy) >= 1 || fabsf(attachment - savedAttach) >= 1;
  if (big && now - lastSaveMs >= 60000) saveState("big mood change");
  else if (moved && now - lastSaveMs >= 600000) saveState("10 minute checkpoint");
}
// Demo of Eq. 3 with a time off typed in by hand: save now, mark that save as made `sec` earlier, then load it
// the same way a power-up does (CRC check, newest copy, Eq. 3 over the time off).
void simulateOff(uint32_t sec) {
  if (!saveState("before the pretend time off")) { say("Can't: nothing could be saved"); return; }
  uint8_t b[10];
  bool bad;
  int slot = loadNewest(b, &bad);
  if (slot < 0) return;
  uint32_t ts = blockTime(b) - sec;
  for (int i = 0; i < 4; i++) b[4 + i] = (uint8_t)(ts >> (8 * i));
  uint16_t c = crc16(b, 8);
  b[8] = (uint8_t)(c & 0xFF);
  b[9] = (uint8_t)(c >> 8);
  prefs.putBytes(SLOT_KEY[slot], b, 10);
  char d[24];
  fmtDuration(sec, d, sizeof(d));
  say("Pretending it was off for %s:", d);
  float m0 = mood, e0 = energy, a0 = attachment;
  bool trusted = rtcTrusted;
  rtcTrusted = true;  // the time off is the typed one, so the clock's state doesn't matter here
  restoreState();
  rtcTrusted = trusted;
  showChange(m0, e0, a0);
  saveState("after the pretend time off");
}
void corruptNewest() {  // test: the next power-up should report it and load the copy before
  uint8_t b[10];
  bool bad;
  int slot = loadNewest(b, &bad);
  if (slot < 0) { say("Nothing saved to corrupt yet"); return; }
  b[0] ^= 0x5A;  // change the mood byte without fixing the CRC
  prefs.putBytes(SLOT_KEY[slot], b, 10);
  say("Corrupted the newest save (%s). Press RESET now (SW1 would save a fresh copy first): it should report the bad "
      "copy and load the one before it.", SLOT_KEY[slot]);
}

// ======================= motion sensor (LSM6DSO32) =======================
// Picked up = lifted (upward acceleration), tipped (tilted from how it sat on the table), turned over (pitch or
// roll rotation; spinning in place while driving doesn't count), or hands under it plus a small move.
// Put down = still for 1.2 s with nobody holding it.
const float LIFT_G = 0.10f, TILT_DEG = 20.0f, TURN_DPS = 45.0f;
const int LIFT_N = 4, TILT_N = 15, TURN_N = 10, FUSE_N = 3;  // readings in a row, 10 ms each
const unsigned long STILL_MS = 1200;
float imuLsbPerG = 8196.7f, imuRangeG = 4.0f;
float axg = 0, ayg = 0, azg = 1, gxd = 0, gyd = 0, gzd = 0;   // latest reading, in g and degrees per second
float lpx = 0, lpy = 0, lpz = 1;                              // smoothed acceleration
float refx = 0, refy = 0, refz = 1, refMag = 1;               // gravity while it sits on the table
float upx = 0, upy = 0, upz = 1;                              // gravity at startup (upright)
float gbx = 0, gby = 0, gbz = 0;                              // gyro bias
float liftG = 0, tiltDeg = 0, turnDps = 0;
int liftN = 0, tiltN = 0, turnN = 0, fuseN = 0, imuFailRun = 0;
unsigned long stillSince = 0, pickedAt = 0, imuReads = 0, imuFails = 0;
int8_t imuOffSign = 0;
bool imuShow = false;

void IRAM_ATTR imuIsr() {
  imuIrqFlag = true;
  imuIrqCount++;
}
bool imuRaw(int16_t* v) {  // gx, gy, gz, ax, ay, az
  uint8_t b[12];
  if (!i2cRead(IMU_ADDR, 0x22, b, 12)) return false;
  for (int i = 0; i < 6; i++) v[i] = (int16_t)(b[2 * i] | (b[2 * i + 1] << 8));
  return true;
}
void setRestRef() {
  float m = sqrtf(lpx * lpx + lpy * lpy + lpz * lpz);
  if (m < 0.5f) return;
  refx = lpx / m;
  refy = lpy / m;
  refz = lpz / m;
  refMag = m;
}
// INT1 (GPIO 18): the sensor's own user offsets remove gravity from its wake-up path only, so INT1 fires when the
// acceleration moves IMU_WAKE_G away from how it sat at rest. The readings themselves keep gravity.
void imuSetupWake() {
  float sgn = imuOffSign ? imuOffSign : 1;
  float g[3] = {refx * refMag, refy * refMag, refz * refMag};
  i2cWrite8(IMU_ADDR, 0x15, 0x08);  // CTRL6_C: user offsets in 15.6 mg steps
  for (int i = 0; i < 3; i++) i2cWrite8(IMU_ADDR, 0x73 + i, (uint8_t)(int8_t)constrain(lroundf(sgn * g[i] / 0.015625f), -127L, 127L));
  if (!imuOffSign) {  // first time: apply the offsets to the readings for a moment to see which way they act
    i2cWrite8(IMU_ADDR, 0x16, 0x02);  // CTRL7_G: offsets on the output
    delay(60);
    int16_t v[6];
    float m = 9;
    if (imuRaw(v)) m = sqrtf((float)v[3] * v[3] + (float)v[4] * v[4] + (float)v[5] * v[5]) / imuLsbPerG;
    i2cWrite8(IMU_ADDR, 0x16, 0x00);  // offsets off the output again
    if (m < 0.3f) imuOffSign = 1;
    else if (m > 1.5f && m < 2.5f) { imuOffSign = -1; imuSetupWake(); return; }
    else { say("Motion sensor: couldn't set up its interrupt (pick-up detection still works)"); return; }
  }
  int ths = constrain((int)lroundf(IMU_WAKE_G / (imuRangeG / 64.0f)), 1, 63);
  i2cWrite8(IMU_ADDR, 0x5C, 0x40);               // WAKE_UP_DUR: 2 readings in a row; threshold steps of range / 64
  i2cWrite8(IMU_ADDR, 0x5B, (uint8_t)(0x40 | ths));  // WAKE_UP_THS: use the offset-corrected path
  i2cWrite8(IMU_ADDR, 0x56, 0x00);               // TAP_CFG0: not latched
  i2cWrite8(IMU_ADDR, 0x58, 0x80);               // TAP_CFG2: interrupts on
  i2cWrite8(IMU_ADDR, 0x5E, 0x20);               // MD1_CFG: wake-up goes to INT1
}
bool imuInit() {
  uint8_t id = 0;
  if (!i2cRead(IMU_ADDR, 0x0F, &id, 1) || id != 0x6C) return false;
  i2cWrite8(IMU_ADDR, 0x12, 0x01);  // CTRL3_C: reset
  delay(30);
  i2cWrite8(IMU_ADDR, 0x12, 0x44);  // CTRL3_C: block data update, register auto-increment
  i2cWrite8(IMU_ADDR, 0x10, 0x40);  // CTRL1_XL: accelerometer 104 Hz, range code 00
  i2cWrite8(IMU_ADDR, 0x11, 0x40);  // CTRL2_G: gyro 104 Hz, 250 dps
  delay(200);
  double s[6] = {0, 0, 0, 0, 0, 0};
  int n = 0;
  for (int k = 0; k < 40; k++) {
    int16_t v[6];
    if (imuRaw(v)) { for (int i = 0; i < 6; i++) s[i] += v[i]; n++; }
    delay(10);
  }
  if (n < 20) return false;
  for (int i = 0; i < 6; i++) s[i] /= n;
  // Range code 00 is 4 g on the LSM6DSO32 (the schematic part) and 2 g on the plain LSM6DSO; gravity tells which.
  float mag = sqrtf((float)(s[3] * s[3] + s[4] * s[4] + s[5] * s[5]));
  if (mag > 12000) { imuLsbPerG = 16393.4f; imuRangeG = 2; }
  else { imuLsbPerG = 8196.7f; imuRangeG = 4; }
  gbx = (float)s[0] * 0.00875f;
  gby = (float)s[1] * 0.00875f;
  gbz = (float)s[2] * 0.00875f;
  lpx = (float)s[3] / imuLsbPerG;
  lpy = (float)s[4] / imuLsbPerG;
  lpz = (float)s[5] / imuLsbPerG;
  setRestRef();
  upx = refx;
  upy = refy;
  upz = refz;
  imuSetupWake();
  return true;
}

void onPickedUp(const char* cause);
void onPutDown(bool onSide);

void imuTick() {  // every 10 ms
  if (!imuOk) return;
  int16_t v[6];
  imuReads++;
  if (!imuRaw(v)) {
    imuFails++;
    if (++imuFailRun == 100) say("Motion sensor: stopped answering");
    return;
  }
  imuFailRun = 0;
  gxd = v[0] * 0.00875f - gbx;
  gyd = v[1] * 0.00875f - gby;
  gzd = v[2] * 0.00875f - gbz;
  axg = v[3] / imuLsbPerG;
  ayg = v[4] / imuLsbPerG;
  azg = v[5] / imuLsbPerG;
  lpx += 0.25f * (axg - lpx);
  lpy += 0.25f * (ayg - lpy);
  lpz += 0.25f * (azg - lpz);
  float m = sqrtf(lpx * lpx + lpy * lpy + lpz * lpz);
  float along = lpx * refx + lpy * refy + lpz * refz;  // acceleration along "up" as it sat on the table
  liftG = along - refMag;                              // above 0 while it's being lifted
  tiltDeg = m > 0.3f ? acosf(clampf(along / m, -1, 1)) * 57.2958f : 90;
  float rot = sqrtf(gxd * gxd + gyd * gyd + gzd * gzd);
  float yaw = gxd * refx + gyd * refy + gzd * refz;    // spinning in place, which driving does: ignored
  turnDps = sqrtf(fmaxf(rot * rot - yaw * yaw, 0));
  float jiggle = fabsf(axg - lpx) + fabsf(ayg - lpy) + fabsf(azg - lpz);
  bool still = fabsf(m - refMag) < 0.05f && rot < 4 && jiggle < 0.06f;
  unsigned long now = millis();
  if (!pickedUp) {
    bool handsUnder = (pads[LSIDE].on && pads[RSIDE].on) || pads[BELLY].on;
    liftN = liftG > LIFT_G ? liftN + 1 : 0;
    tiltN = tiltDeg > TILT_DEG ? tiltN + 1 : 0;
    turnN = turnDps > TURN_DPS ? turnN + 1 : 0;
    fuseN = (handsUnder && (liftG > 0.05f || tiltDeg > 10)) ? fuseN + 1 : 0;
    const char* why = liftN >= LIFT_N ? "lifted" : tiltN >= TILT_N ? "tipped" : turnN >= TURN_N ? "turned over"
                    : fuseN >= FUSE_N ? "hands under it" : NULL;
    if (why) {
      liftN = tiltN = turnN = fuseN = 0;
      onPickedUp(why);
      return;
    }
    if (still && m > 0.5f) {  // follow a slightly sloped table and the gyro's slow drift
      refx += 0.002f * (lpx / m - refx);
      refy += 0.002f * (lpy / m - refy);
      refz += 0.002f * (lpz / m - refz);
      float rm = sqrtf(refx * refx + refy * refy + refz * refz);
      refx /= rm;
      refy /= rm;
      refz /= rm;
      refMag += 0.002f * (m - refMag);
      gbx += 0.002f * gxd;
      gby += 0.002f * gyd;
      gbz += 0.002f * gzd;
    }
  } else {
    bool holding = (pads[LSIDE].on && pads[RSIDE].on) || pads[BELLY].on || sessHold;
    if (still && !holding) {
      if (!stillSince) stillSince = now;
      if (now - stillSince >= STILL_MS && now - pickedAt >= 1500) {
        stillSince = 0;
        float up = (lpx * upx + lpy * upy + lpz * upz) / (m > 0.3f ? m : 1);
        setRestRef();
        imuSetupWake();  // the interrupt's offsets follow the new resting position
        onPutDown(up < 0.64f);  // more than about 50 degrees from upright
      }
    } else {
      stillSince = 0;
    }
  }
}
// A fresh reading right when INT1 fires: is it going up or tipping? The wheels' own starts and stops shake it too,
// but driving pushes it sideways, not up, so this keeps the interrupt from stopping ordinary moves.
bool liftCue() {
  int16_t v[6];
  if (!imuRaw(v)) return true;  // can't tell, so play safe
  float ax = v[3] / imuLsbPerG, ay = v[4] / imuLsbPerG, az = v[5] / imuLsbPerG;
  float m = sqrtf(ax * ax + ay * ay + az * az);
  float along = ax * refx + ay * refy + az * refz;
  float gx = v[0] * 0.00875f - gbx, gy = v[1] * 0.00875f - gby, gz = v[2] * 0.00875f - gbz;
  float rot2 = gx * gx + gy * gy + gz * gz, yaw = gx * refx + gy * refy + gz * refz;
  float tilt = m > 0.3f ? acosf(clampf(along / m, -1, 1)) * 57.2958f : 90;
  return along - refMag > 0.10f || tilt > 35 || sqrtf(fmaxf(rot2 - yaw * yaw, 0)) > 40;
}
void printImu() {
  say("accel %+.2f %+.2f %+.2f g | lift %+.2f g | tilt %.0f deg | tipping %.0f dps | interrupts %lu | failed reads %lu of %lu | %s",
      axg, ayg, azg, liftG, tiltDeg, turnDps, (unsigned long)imuIrqCount, imuFails, imuReads, pickedUp ? "picked up" : "on the table");
}

// ======================= wheel movement (non-blocking, encoder distance) =======================
// Each move is a list of segments. Each wheel runs at MOVE_POWER_PCT until its encoder says it has gone its
// distance, then brakes (with MOVE_POWER_PCT = 0, a PI speed loop at MOVE_SPEED_CMS instead). The move stops at
// once if it's picked up, touched, an encoder goes quiet, or it would go more than MAX_FORWARD_CM forward from
// where it was set down.
const float SPEED_KP = 2.0f, SPEED_KI = 40.0f, DUTY_START = 35.0f, KICK_PCT = 60.0f;
const unsigned long KICK_MS = 80;
Seg segs[6];
int nSegs = 0, segIdx = 0, afterSound = -1;
unsigned long segT0 = 0, ctlAt = 0;
long segL0 = 0, segR0 = 0, lastCL = 0, lastCR = 0;
float intL = 0, intR = 0;
bool doneL = false, doneR = false;

float segForwardCm() {  // forward progress of the current segment (turning in place adds nothing)
  const Seg& s = segs[segIdx];
  float l = labs(encL - segL0) / COUNTS_PER_CM, r = labs(encR - segR0) / COUNTS_PER_CM;
  return ((s.l > 0 ? l : (s.l < 0 ? -l : 0)) + (s.r > 0 ? r : (s.r < 0 ? -r : 0))) / 2;
}
void segBegin() {
  segT0 = ctlAt = millis();
  segL0 = lastCL = encL;
  segR0 = lastCR = encR;
  intL = intR = DUTY_START;
  doneL = fabsf(segs[segIdx].l) < 0.05f;
  doneR = fabsf(segs[segIdx].r) < 0.05f;
}
bool motionStart(const Seg* s, int n, int sndAfter) {
  if (!ENABLE_MOVEMENT || movementFault || pickedUp || motionActive || tailBusy() || !petOn || n <= 0) return false;
  nSegs = n < 6 ? n : 6;
  for (int i = 0; i < nSegs; i++) segs[i] = s[i];
  segIdx = 0;
  afterSound = sndAfter;
  digitalWrite(NSLEEP, HIGH);  // wake the DRV8833
  delay(2);
  motionActive = true;
  segBegin();
  return true;
}
void motionEnd(bool brake) {
  if (brake) { motorsBrake(); delay(60); }
  motorsOff();
  motionActive = false;
}
void motionAbort(const char* why) {
  if (!motionActive) return;
  netForwardCm += segForwardCm();
  motionEnd(true);
  afterSound = -1;
  if ((long)(nextIdleAt - (millis() + 3000)) < 0) nextIdleAt = millis() + 3000;  // let whatever stopped it play out
  say("  wheels stopped: %s", why);
}
// one 20 ms speed-control step for one wheel; returns its signed duty (0 once the wheel has gone its distance)
int wheelCtl(long c, long c0, long& last, float goal, float& integ, bool& done, float dt, unsigned long el) {
  float v = labs(c - last) / COUNTS_PER_CM / dt;
  last = c;
  if (done) return 0;
  float remain = fabsf(goal) - labs(c - c0) / COUNTS_PER_CM;
  if (remain <= 0) { done = true; return 0; }
  if (MOVE_POWER_PCT > 0) {  // fixed power: no speed control
    int p = MOVE_POWER_PCT * MOTOR_FULL / 100;
    return goal > 0 ? p : -p;
  }
  float vt = fminf(MOVE_SPEED_CMS, fmaxf(3.0f, 2.5f * remain));  // eases off over the last few cm
  vt = fminf(vt, 3.0f + MOVE_SPEED_CMS * el / 250.0f);          // and eases in over 250 ms
  float e = vt - v;
  integ = clampf(integ + SPEED_KI * e * dt, 10, 100);
  float duty = clampf(integ + SPEED_KP * e, 0, 100);
  if (el < KICK_MS && v < 1.0f) duty = fmaxf(duty, KICK_PCT);     // a short push to get the gearbox turning
  int d = (int)(duty * MOTOR_FULL / 100);
  return goal > 0 ? d : -d;
}
void motionTick() {
  if (!motionActive) return;
  unsigned long now = millis();
  if (now - ctlAt < 20) return;
  float dt = (now - ctlAt) / 1000.0f;
  ctlAt = now;
  unsigned long el = now - segT0;
  const Seg& s = segs[segIdx];
  long cl = encL, cr = encR;
  if (el > 250) {
    const char* side = (!doneL && labs(cl - segL0) < 5) ? "left" : (!doneR && labs(cr - segR0) < 5) ? "right" : NULL;
    if (side) {
      movementFault = true;
      char why[150];
      snprintf(why, sizeof(why), "the %s wheel isn't turning or its encoder isn't counting. Wheel movement is off until "
               "a restart or a d drive test (m tests the motors).", side);
      motionAbort(why);
      return;
    }
  }
  float far = fmaxf(fabsf(s.l), fabsf(s.r));
  if (el > (unsigned long)(far / MOVE_SPEED_CMS * 3000.0f) + 1000) { motionAbort("took too long"); return; }
  if (netForwardCm + segForwardCm() > MAX_FORWARD_CM + 0.5f) { motionAbort("10 cm forward limit"); return; }
  int dl = wheelCtl(cl, segL0, lastCL, s.l, intL, doneL, dt, el);
  int dr = wheelCtl(cr, segR0, lastCR, s.r, intR, doneR, dt, el);
  if (doneL && doneR) {
    netForwardCm += segForwardCm();
    motorsBrake();
    delay(60);
    if (++segIdx >= nSegs) {
      motionEnd(false);
      if (afterSound >= 0) playNow((uint8_t)afterSound);
      return;
    }
    segBegin();
    return;
  }
  if (doneL) motorBrakeOne(motL); else motorDrive(motL, dl);
  if (doneR) motorBrakeOne(motR); else motorDrive(motR, dr);
}
void waitMotion() {  // for the tests: runs the move to the end, still watching for a pick-up
  unsigned long t = millis();
  while (motionActive) {
    if (millis() - t >= 10) {
      t = millis();
      imuTick();
      motionTick();
    }
    if (imuIrqFlag) { imuIrqFlag = false; if (liftCue()) motionAbort("motion sensor interrupt: lifted"); }
    if (stopRequested()) motionAbort("stopped by x");
  }
}
float arcCm(float deg) { return deg * PI / 180.0f * TRACK_CM / 2; }  // each wheel's travel to turn in place

// ======================= touch sensing =======================
// Every pad is read every 10 ms and runs its own detector, so each one tunes itself to its own wire, spot and noise.
//  - Baseline: follows slow drift with the moving average from the design, baseline += BASE_ALPHA * (reading -
//    baseline). It stops while the pad is touched (a resting hand never becomes the new normal) and while the cat's
//    own wheels, tail or speaker run.
//  - Noise, learned three ways: jitter (reading to reading), drift (how far it strays from its baseline while nobody
//    touches the cat), and how much the cat's own wheels, tail and speaker disturb it, learned separately for each
//    and for each mix of them, since a pad by the tail servo may shrug off the speaker. A touch has to rise above the
//    baseline by a few times whichever of these is biggest right now, and by at least its TOUCH_MIN_FRAC.
//  - A finger lands fast. A rise that got there without a quick climb in the last half second is drift creeping up:
//    it's ignored, the baseline moves up to meet it, and that pad gets a little stricter for a few minutes.
//  - Typical touch size, learned from real touches: that extra strictness never goes past most of a normal touch.
// Across pads:
//  - When most of the untouched pads rise together, it's electrical noise reaching every wire at once (a motor
//    starting, the USB cable moving), not a hand, so that shared rise is taken off every pad first.
//  - A weak rise next to a much stronger touch is the hand's field reaching a neighboring pad, not a second touch.
const float BASE_ALPHA = 0.001f;       // design value: about a 10 s time constant at one reading per 10 ms
const float BASE_ALPHA_DOWN = 0.02f;   // a touch only raises the reading, so a reading that stays well below the
                                       // baseline is never a touch; the baseline follows it down fast
const float NOISE_ALPHA = 0.005f;      // jitter, averaged over about 2 s
const float DRIFT_ALPHA = 0.001f;      // drift, averaged over about 10 s
const float BUSY_ALPHA = 0.01f;        // noise while its own wheels, tail or speaker run, averaged over 1 s of that
const unsigned long OWN_TAIL_MS[3] = {250, 300, 100};  // wheels, tail, speaker: their noise outlasts them this long
const float TOUCH_NOISE_MULT = 5.0f;   // times the jitter, or the noise while its own parts run
const float DRIFT_MULT = 3.0f;         // times the drift (slow, so drift that crosses is caught as a creep anyway)
const int DEBOUNCE = 3;                // 3 readings in a row (30 ms), the design's shortest tap
const int DEBOUNCE_BUSY = 5;           // 50 ms while its own wheels or tail move
const unsigned long BUSY_LEARN_MS = 3000;   // until it has heard a mix this long, it's 1.5x stricter during it
const float RISE_FRAC = 0.4f;          // a touch climbed at least 40% of its threshold within 0.16 s, not long ago
const float MARGIN_STEP = 1.1f;        // each ignored creep makes that pad 10% stricter,
const float MARGIN_MAX = 1.5f;         // up to 1.5x,
const float MARGIN_RELAX_S = 300.0f;   // easing back over about 5 minutes
const float SIG_CAP = 0.45f;           // that strictness never asks for more than 45% of a typical touch on the pad
const float SHARED_MIN = 0.3f;         // a shared rise smaller than this (in thresholds) is just noise
const float NEIGHBOR_FRAC = 0.25f;     // a rise under a quarter of another pad's (each as a share of its baseline)
const float NEIGHBOR_MAX = 2.5f;       // ...and under 2.5 thresholds is that touch reaching over, not a new one
const unsigned long HANDS_OFF_MS = 300;     // noise is only learned with no hand on the cat (and not just after)
const unsigned long BLIP_MS = 60;      // contacts shorter than this are glitches, not a finger
const unsigned long STUCK_MS = 60000;  // "touched" for a minute straight is drift, not a hand: reset that pad
bool showPresses = false;
unsigned long ownUntil[3] = {0, 0, 0}, heardMs[8] = {0, 0, 0, 0, 0, 0, 0, 0}, lastHandAt = 0, sharedLogAt = 0;

// median of the last 3 readings (drops one-off spikes), then light smoothing
float padFilter(PadState& p, float raw) {
  float med = fmaxf(fminf(raw, p.r1), fminf(fmaxf(raw, p.r1), p.r2));
  p.r2 = p.r1;
  p.r1 = raw;
  p.prev = p.filt;
  p.filt += 0.5f * (med - p.filt);
  return p.filt;
}
// which of its own noisy parts are running or just stopped: 1 wheels, 2 tail, 4 speaker (0: none)
uint8_t ownNoise(unsigned long now) {
  bool running[3] = {motionActive, tailBusy(), audioBusy};
  uint8_t m = 0;
  for (int k = 0; k < 3; k++) {
    if (running[k]) ownUntil[k] = now + OWN_TAIL_MS[k];
    if ((long)(ownUntil[k] - now) > 0) m |= (uint8_t)(1 << k);
  }
  return m;
}
// how far above its baseline pad i must rise to count as touched, with that mix of its own parts running
float padThreshold(int i, uint8_t own) {
  PadState& p = pads[i];
  float v = p.var;
  bool unsure = false;
  if (own) {
    v = fmaxf(v, p.bvar[own]);
    if (heardMs[own] < BUSY_LEARN_MS) {  // a mix it hasn't heard enough yet: what it knows of each part, and 1.5x
      unsure = true;
      for (int k = 1; k < 8; k++) if ((k & own) == k && heardMs[k] >= BUSY_LEARN_MS) v = fmaxf(v, p.bvar[k]);
    }
  }
  float thr = fmaxf(fmaxf(TOUCH_NOISE_MULT * sqrtf(v), DRIFT_MULT * sqrtf(p.wvar)), TOUCH_MIN_FRAC[i] * p.base);
  if (unsure) thr *= 1.5f;
  float t = thr * p.margin;
  if (p.nTouch >= 3) t = fminf(t, fmaxf(thr, SIG_CAP * p.sig));
  return fmaxf(t, 1.0f);
}
void sortFloats(float* a, int n) {
  for (int i = 1; i < n; i++) {
    float v = a[i];
    int j = i - 1;
    while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; }
    a[j + 1] = v;
  }
}
void touchCalibrate() {
  say("Touch: calibrating, hands off for 1 s...");
  const int N = 100;
  static float lvl[NPADS][N], jump[NPADS][N];
  for (int i = 0; i < NPADS; i++) pads[i].r1 = pads[i].r2 = pads[i].filt = pads[i].prev = (float)touchRead(PAD_PIN[i]);
  for (int k = 0; k < 10 + N; k++) {  // the first 10 readings only settle the filter
    for (int i = 0; i < NPADS; i++) {
      padFilter(pads[i], (float)touchRead(PAD_PIN[i]));
      if (k >= 10) { lvl[i][k - 10] = pads[i].filt; jump[i][k - 10] = fabsf(pads[i].filt - pads[i].prev); }
    }
    delay(10);
  }
  bool problem = false;
  for (int i = 0; i < NPADS; i++) {
    PadState& p = pads[i];
    sortFloats(lvl[i], N);
    sortFloats(jump[i], N);
    // A touch can only raise the reading, so the low end of the readings is the untouched level even if a hand
    // was on it for part of the second. The middle jump gives the noise (times 1.9, because the filter makes
    // neighboring readings alike). Drift and its own motors' noise are learned as it runs. The typical touch size
    // is kept, because recalibrating doesn't change how big a touch is.
    p.base = lvl[i][N / 4];
    float sd = 1.9f * jump[i][N / 2] / 0.6745f;
    p.var = p.wvar = sd * sd;
    for (int k = 0; k < 8; k++) p.bvar[k] = 0;
    p.margin = 1;
    p.peak = p.steep = 0;
    for (int k = 0; k < 16; k++) p.hist[k] = 0;
    p.hi = 0;
    p.on = false;
    p.count = p.below = 0;
    p.ignored = 0;
    p.downAt = p.upAt = 0;
    if (p.base < 1.0f) { say("Touch: %s reads 0, check its pin", PAD_NAME[i]); problem = true; }
    else if (sd > 0.02f * p.base) { say("Touch: %s is very noisy, check its wire", PAD_NAME[i]); problem = true; }
  }
  for (int k = 0; k < 8; k++) heardMs[k] = 0;
  say(problem ? "Touch: ready, see the warning above" : "Touch: ready");
}

void padDown(int i);
void padUp(int i);

// crossed the threshold without landing like a finger: drift. Meet it and make this pad a little stricter.
void padCreep(int i) {
  PadState& p = pads[i];
  p.base = p.filt;
  p.margin = fminf(MARGIN_MAX, p.margin * MARGIN_STEP);
  if (p.ignored < 65535) p.ignored++;
  if (showPresses) say("  ignored %s: it crept up instead of landing (drift, not a finger)", PAD_NAME[i]);
}
// a touch just ended: learn how big a real touch on this pad is (only from touches well clear of the noise)
void padLearn(int i, float thr) {
  PadState& p = pads[i];
  if (millis() - p.downAt < BLIP_MS || p.peak < 2.0f * thr) return;
  float pk = p.peak;
  if (p.nTouch) pk = fminf(fmaxf(pk, 0.5f * p.sig), 2.0f * p.sig);
  p.sig = p.nTouch ? p.sig + 0.2f * (pk - p.sig) : pk;
  if (p.nTouch < 65535) p.nTouch++;
}

void touchUpdate() {
  unsigned long now = millis();
  uint8_t own = ownNoise(now);
  bool hand = false;
  for (int i = 0; i < NPADS; i++) if (pads[i].on) hand = true;
  if (hand) lastHandAt = now;
  bool handsOff = !hand && now - lastHandAt >= HANDS_OFF_MS;
  if (own && handsOff && heardMs[own] < BUSY_LEARN_MS) heardMs[own] += 10;
  float rise[NPADS], thr[NPADS], r[NPADS], frac[NPADS], zf[NPADS], zt[NPADS];
  int nOff = 0;
  for (int i = 0; i < NPADS; i++) {
    PadState& p = pads[i];
    padFilter(p, (float)touchRead(PAD_PIN[i]));
    rise[i] = p.filt - p.base;
    thr[i] = padThreshold(i, own);
    if (!p.on) { zt[nOff] = rise[i] / thr[i]; zf[nOff] = rise[i] / fmaxf(p.base, 1.0f); nOff++; }
  }
  // the shared rise: the middle of the untouched pads, as a fraction of each one's baseline
  float shared = 0;
  if (nOff >= 4) {
    sortFloats(zt, nOff);
    if (zt[(nOff - 1) / 2] >= SHARED_MIN) { sortFloats(zf, nOff); shared = zf[(nOff - 1) / 2]; }
  }
  for (int i = 0; i < NPADS; i++) {
    PadState& p = pads[i];
    r[i] = rise[i] - shared * p.base;
    frac[i] = r[i] / fmaxf(p.base, 1.0f);
    float fast = r[i] - p.hist[p.hi];  // how much it rose in the last 0.16 s
    p.hist[p.hi] = r[i];
    p.hi = (p.hi + 1) & 15;
    p.steep = fmaxf(fast, 0.98f * p.steep);  // the steepest recent climb, fading over about half a second
  }
  bool sharedStopped = false;
  for (int i = 0; i < NPADS; i++) {
    PadState& p = pads[i];
    if (!p.on) {
      p.margin = 1.0f + (p.margin - 1.0f) * (1.0f - 0.01f / MARGIN_RELAX_S);
      if (own && handsOff) {  // how much this mix of its own parts disturbs this pad, spikes and all
        float w = fminf(fabsf(r[i]), 2.0f * thr[i]);
        p.bvar[own] += BUSY_ALPHA * (w * w - p.bvar[own]);
      }
      if (r[i] > thr[i]) {
        p.below = 0;
        if (++p.count >= ((own & 3) ? DEBOUNCE_BUSY : DEBOUNCE)) {
          p.count = 0;
          float other = 0;
          for (int j = 0; j < NPADS; j++) if (j != i && frac[j] > other) other = frac[j];
          if (r[i] < NEIGHBOR_MAX * thr[i] && frac[i] < NEIGHBOR_FRAC * other) continue;  // another touch reaching over
          if (p.steep < RISE_FRAC * thr[i]) { padCreep(i); continue; }
          p.on = true;
          p.peak = r[i];
          p.downAt = now;
          padDown(i);
        }
        continue;
      }
      if (rise[i] > thr[i]) sharedStopped = true;  // it would have counted without taking off the shared rise
      p.count = 0;
      float sd = sqrtf(fmaxf(p.var, p.wvar));
      if (rise[i] < -3.0f * sd) {  // well below the baseline for 0.3 s: follow it down fast
        if (p.below < 30) p.below++;
        else p.base += BASE_ALPHA_DOWN * (p.filt - p.base);
      } else {
        p.below = 0;
        if (!own) p.base += BASE_ALPHA * (p.filt - p.base);
      }
      if (handsOff && !own) {
        float d = 1.6f * fminf(fabsf(p.filt - p.prev), 0.5f * thr[i]);  // jump since the last reading (times 1.6
        p.var += NOISE_ALPHA * (d * d - p.var);                       // for the filter), capped
        float w = fminf(fabsf(r[i]), thr[i]);
        p.wvar += DRIFT_ALPHA * (w * w - p.wvar);
      }
    } else {
      if (r[i] > p.peak) p.peak = r[i];
      if (r[i] < 0.5f * thr[i]) {  // lets go at half the touch threshold, so it doesn't flicker at the edge
        if (++p.count >= DEBOUNCE) { p.on = false; p.count = 0; p.upAt = now; padLearn(i, thr[i]); padUp(i); }
      } else {
        p.count = 0;
      }
      if (p.on && now - p.downAt > STUCK_MS) {
        if (p.peak < 2.0f * thr[i]) {  // weak all along: drift, so this pad gets a little stricter too
          p.margin = fminf(MARGIN_MAX, p.margin * MARGIN_STEP);
          if (p.ignored < 65535) p.ignored++;
        }
        p.base = p.filt;
        p.on = false;
        p.count = 0;
        p.upAt = now;
        say("%s: reset, it read as touched for a minute straight", PAD_NAME[i]);
        padUp(i);
      }
    }
  }
  if (sharedStopped && showPresses && now - sharedLogAt >= 1000) {
    sharedLogAt = now;
    say("  ignored: most pads rose together (electrical noise, not a hand)");
  }
}
void printTouchNumbers() {  // debug: one snapshot, in raw sensor counts
  say("Touch, in sensor counts: how far each pad must rise to count, still and while its own parts run");
  for (int i = 0; i < NPADS; i++) {
    PadState& p = pads[i];
    say("%-10s rise %+6ld  needs +%ld (wheels +%ld, tail +%ld, sound +%ld)  touch ~%ld from %u  ignored %u%s",
        PAD_NAME[i], (long)(p.filt - p.base), (long)padThreshold(i, 0), (long)padThreshold(i, 1),
        (long)padThreshold(i, 2), (long)padThreshold(i, 4), (long)p.sig, (unsigned)p.nTouch, (unsigned)p.ignored,
        p.on ? "  TOUCHED" : "");
  }
}

// ======================= what kind of touch it was =======================
// From the design: a tap is one pad for 30 to 300 ms, a pet is the next pad along the back within 600 ms (head to
// tail), and a hold is a touch still there after 1 s. Added: pats (taps repeated on the same area), petting the
// wrong way (tail to head), and a hug (both sides at once).
const unsigned long TAP_MAX_MS = 300, PET_WINDOW_MS = 600, HOLD_MS = 1000;
const unsigned long STROKE_MIN_GAP_MS = 60;  // pads landing closer together than this are a whole hand, not a stroke
const unsigned long STROKE_GAP_MS = 120;     // a stroke may lift off a pad this long before reaching the next one
const unsigned long PAT_GAP_MS = 800;        // taps on the same area this close together are pats
const unsigned long HUG_MS = 300;            // both sides held this long is a hug
const unsigned long STREAK_MS = 6000;        // pets this close together count as "in a row"
const int CHAIN[4] = {HEAD, BACK1, BACK2, BACK3};  // head to tail, the way a cat likes to be petted

bool sessStroke = false, sessHug = false;  // one touch lasts until every pad lets go
uint8_t sessMask = 0, pendMask = 0;
int sessFirst = -1;
unsigned long sessStart = 0, pendAt = 0, pendDur = 0;
int lastTapArea = -1, tapCount = 0, runDir = 0, petCount = 0;
unsigned long lastTapAt = 0, runAt = 0, lastPetAt = 0;

int areaOf(int p) {
  switch (p) {
    case HEAD: return A_HEAD;
    case BACK1: case BACK2: case BACK3: return A_BACK;
    case LSIDE: return A_LEFT;
    case RSIDE: return A_RIGHT;
    case CHEST: return A_CHEST;
    default: return A_BELLY;
  }
}
int chainPos(int p) {
  for (int k = 0; k < 4; k++) if (CHAIN[k] == p) return k;
  return -1;
}
uint8_t padsOnMask() {
  uint8_t m = 0;
  for (int i = 0; i < NPADS; i++) if (pads[i].on) m |= (uint8_t)(1 << i);
  return m;
}
void padList(uint8_t mask, char* out, int n) {  // "Back1 + Back2"
  int len = 0;
  out[0] = 0;
  for (int i = 0; i < NPADS && len < n - 1; i++)
    if (mask & (1 << i)) len += snprintf(out + len, n - len, "%s%s", len ? " + " : "", PAD_NAME[i]);
}
// true if pad q was touched a moment before now (not at the same instant) and is still touched or only just let go
bool linked(int q, unsigned long now) {
  if (!pads[q].downAt) return false;
  unsigned long since = now - pads[q].downAt;
  if (since < STROKE_MIN_GAP_MS || since > PET_WINDOW_MS) return false;
  return pads[q].on || now - pads[q].upAt <= STROKE_GAP_MS;
}
// +1 if pad i carries on a head-to-tail stroke, -1 if tail to head, 0 if neither
int strokeDir(int i, unsigned long now) {
  int k = chainPos(i);
  if (k < 0) return 0;
  bool fwd = k > 0 && linked(CHAIN[k - 1], now);
  bool back = k < 3 && linked(CHAIN[k + 1], now);
  if (fwd == back) return 0;  // neither, or a hand landing on both neighbors at once
  return fwd ? 1 : -1;
}
// The first sign that it felt something, within 100 ms of the touch and before it knows what kind of touch it is.
void acknowledge() {
  if (!faceHeld) setExpr(FX_BLINK, 120);
  if (ACK_SOUND && audioIdle()) playSound(SND_ACK);
}

void reactTap(int area, int count, const char* who, const char* kind, float sec);
void reactPet(int dir, int streak);
void reactHoldStart(uint8_t mask, const char* who);
void reactHoldTick();
void reactHoldEnd(unsigned long dur);
void reactHug();
void motionAbort(const char* why);

void onStroke(int dir) {
  unsigned long now = millis();
  sessStroke = true;
  bool sameStroke = dir == runDir && now - runAt <= PET_WINDOW_MS;
  runDir = dir;
  runAt = now;
  if (sameStroke) {  // the same stroke reaching the next pad: keep the face up a little longer
    if (faceUntil) faceUntil = now + 2500;
    return;
  }
  if (dir > 0) {
    petCount = now - lastPetAt <= STREAK_MS ? petCount + 1 : 1;
    lastPetAt = now;
  } else {
    petCount = 0;
  }
  reactPet(dir, petCount);
}
void fireTap() {
  if (pendPad < 0) return;
  int area = areaOf(pendPad);
  unsigned long now = millis();
  tapCount = (area == lastTapArea && now - lastTapAt <= PAT_GAP_MS) ? tapCount + 1 : 1;
  lastTapArea = area;
  lastTapAt = now;
  char who[96];
  padList(pendMask, who, sizeof(who));
  pendPad = -1;
  reactTap(area, tapCount, who, pendDur <= TAP_MAX_MS ? "tap" : "touch", pendDur / 1000.0f);
}
void padDown(int i) {
  unsigned long now = millis();
  lastTouchAt = now;
  if (motionActive) motionAbort("touched");  // a cat stops when you touch it
  int dir = strokeDir(i, now);
  if (pendPad >= 0) {
    if (dir != 0) pendPad = -1;  // that tap was the start of this stroke
    else fireTap();
  }
  if (!sessOn) {
    sessOn = true;
    sessStroke = sessHug = sessHold = false;
    sessMask = 0;
    sessFirst = i;
    sessStart = now;
    if (dir == 0) acknowledge();
  }
  sessMask |= (uint8_t)(1 << i);
  if (showPresses) say("  press %s", PAD_NAME[i]);
  if (dir != 0) onStroke(dir);
}
void padUp(int i) {
  unsigned long now = millis();
  lastTouchAt = now;
  if (showPresses) say("  release %s (%.2f s)", PAD_NAME[i], (now - pads[i].downAt) / 1000.0f);
  if (padsOnMask()) return;  // another pad is still touched, so this touch isn't over
  sessOn = false;
  unsigned long dur = now - sessStart;
  if (sessHold) {
    sessHold = false;
    reactHoldEnd(dur);
    return;
  }
  if (sessStroke || sessHug || dur < BLIP_MS) return;
  pendPad = sessFirst;
  pendMask = sessMask;
  pendDur = dur;
  pendAt = now;
  if (chainPos(sessFirst) < 0) fireTap();  // only head and back taps can start a stroke, so only they wait
}
void gestureUpdate() {
  unsigned long now = millis();
  if (pendPad >= 0 && now - pendAt >= STROKE_GAP_MS) fireTap();
  if (!sessOn) return;
  if (!sessHug && !pickedUp && pads[LSIDE].on && pads[RSIDE].on && now - pads[LSIDE].downAt >= HUG_MS &&
      now - pads[RSIDE].downAt >= HUG_MS) {  // once it's picked up, hands on both sides are just holding it
    sessHug = true;
    reactHug();
  }
  if (sessHold) { reactHoldTick(); return; }
  for (int i = 0; i < NPADS; i++) {
    if (pads[i].on && now - pads[i].downAt >= HOLD_MS) {
      uint8_t m = padsOnMask();
      char who[96];
      padList(m, who, sizeof(who));
      sessHold = true;
      reactHoldStart(m, who);
      break;
    }
  }
}

// ======================= reactions: what it does depends on how it feels =======================
// Mood picks the flavor (happy is playful, lonely begs for attention), energy sets how big the tail wags are and
// whether it's too sleepy to bother, and attachment decides how it takes rough handling and being picked up.
int tailAmp() { return 15 + (int)(25 * energy / 100); }  // degrees
int wags(int base) {
  if (isSleepy()) return 0;
  int n = (int)lroundf(base * (0.5f + energy / 100.0f));
  return n < 1 ? 1 : (n > 6 ? 6 : n);
}
int wagMs(int base) { return (int)(base * (1.4f - energy / 250.0f)); }  // slower when tired
void react(int face, unsigned long faceMs, int snd, int nWags, int halfMs) {
  setExpr(face, faceMs);
  if (snd >= 0 && !(audioBusy && curSound == snd)) playNow((uint8_t)snd);  // a purr already going keeps going
  if (nWags > 0) wag(nWags, halfMs, tailAmp());
}

void reactTap(int area, int count, const char* who, const char* kind, float sec) {
  float m0 = mood, e0 = energy, a0 = attachment;
  bool sleepy = isSleepy();
  int look = area == A_LEFT ? FX_LOOK_VR : FX_LOOK_VL;  // the cat's left is the viewer's right
  const char* sideName = area == A_LEFT ? "Left side" : "Right side";
  const char* lookName = area == A_LEFT ? "left" : "right";
  if (count >= 2) {  // pats: the same area again within 0.8 s
    switch (area) {
      case A_HEAD:
        if (sleepy) { say("Head: pats x%d -> sleepy purr, content eyes", count); react(FX_CONTENT, 2000, SND_PURR, 0, 0); nudge(3, 1, 0.5f); }
        else { say("Head: pats x%d -> meow, happy eyes, tail wag", count); react(FX_HAPPY, 2000, SND_MEOW, wags(3), wagMs(150)); nudge(3, 3, 0.5f); }
        break;
      case A_BACK:
        say("Back: pats x%d -> chirp, happy eyes, tail wag", count);
        react(FX_HAPPY, 1500, SND_CHIRP, wags(2), wagMs(180));
        nudge(3, 3, 0.4f);
        break;
      case A_CHEST:
        say("Chest: scratches x%d -> trill, heart eyes", count);
        react(FX_HEART, 2000, SND_TRILL, wags(2), wagMs(200));
        nudge(4, 2, 0.6f);
        break;
      case A_LEFT: case A_RIGHT:
        say("%s: pokes x%d -> chirp, looks %s", sideName, count, lookName);
        react(look, 1500, SND_CHIRP, wags(1), wagMs(200));
        nudge(1, 3, 0.1f);
        break;
      default:
        if (isBonded()) { say("Belly: pokes x%d -> playful squeak, happy eyes (it trusts you)", count); react(FX_HAPPY, 1500, SND_SQUEAK, wags(2), 120); nudge(1, 4, 0.2f); }
        else { say("Belly: pokes x%d -> hiss, annoyed eyes, tail flick", count); react(FX_ANNOYED, 2000, SND_HISS, 3, 100); nudge(-4, 4, -0.5f); }
        break;
    }
    showChange(m0, e0, a0);
    return;
  }
  switch (area) {
    case A_HEAD:
      if (feel == F_LONELY) { say("%s: %s (%.2f s) -> meow, wide eyes (attention at last)", who, kind, sec); react(FX_SURPRISED, 1300, SND_MEOW, wags(1), wagMs(250)); }
      else if (sleepy) { say("%s: %s (%.2f s) -> sleepy mrrp", who, kind, sec); react(FX_SLEEPY, 1200, SND_MRRP, 0, 0); }
      else if (feel == F_HAPPY) { say("%s: %s (%.2f s) -> chirp, happy eyes, tail wag", who, kind, sec); react(FX_HAPPY, 1200, SND_CHIRP, wags(1), wagMs(200)); }
      else { say("%s: %s (%.2f s) -> mrrp, happy eyes", who, kind, sec); react(FX_HAPPY, 1000, SND_MRRP, 0, 0); }
      nudge(2, 2, 0.3f);
      break;
    case A_BACK:
      if (feel == F_LONELY) { say("%s: %s (%.2f s) -> meow, looks back at you", who, kind, sec); react(FX_SURPRISED, 1200, SND_MEOW, 0, 0); }
      else { say("%s: %s (%.2f s) -> mrrp, content eyes", who, kind, sec); react(FX_CONTENT, 1000, SND_MRRP, wags(1), wagMs(250)); }
      nudge(2, 1, 0.3f);
      break;
    case A_CHEST:
      if (feel == F_HAPPY && !sleepy) { say("%s: %s (%.2f s) -> trill, happy eyes", who, kind, sec); react(FX_HAPPY, 1200, SND_TRILL, 0, 0); }
      else { say("%s: %s (%.2f s) -> mrrp, content eyes", who, kind, sec); react(FX_CONTENT, 1200, SND_MRRP, 0, 0); }
      nudge(2, 1, 0.3f);
      break;
    case A_LEFT: case A_RIGHT:
      say("%s: %s (%.2f s) -> %s, looks %s", who, kind, sec, feel == F_LONELY ? "meow" : "mrrp", lookName);
      react(look, 1200, feel == F_LONELY ? SND_MEOW : SND_MRRP, 0, 0);
      nudge(1, 2, 0.2f);
      break;
    default:  // belly
      if (isBonded()) { say("%s: %s (%.2f s) -> squeak, happy eyes (it trusts you)", who, kind, sec); react(FX_HAPPY, 1200, SND_SQUEAK, 0, 0); nudge(1, 2, 0.1f); }
      else { say("%s: %s (%.2f s) -> squeak, surprised eyes", who, kind, sec); react(FX_SURPRISED, 1200, SND_SQUEAK, 0, 0); nudge(-2, 3, -0.2f); }
      break;
  }
  showChange(m0, e0, a0);
}

void reactPet(int dir, int streak) {
  float m0 = mood, e0 = energy, a0 = attachment;
  if (dir < 0) {
    if (isBonded()) { say("Back: pet the wrong way (tail to head) -> grumble, annoyed eyes (puts up with it)"); react(FX_ANNOYED, 1200, SND_GRUMBLE, 0, 0); nudge(-2, 2, 0); }
    else {
      say("Back: pet the wrong way (tail to head) -> hiss, annoyed eyes, tail flick");
      react(FX_ANNOYED, 1800, SND_HISS, 2, 110);
      nudge(-5, 3, -0.5f);
    }
  } else if (isSleepy()) {
    say("Back: pet, head to tail -> slow purr, sleepy eyes");
    react(FX_SLEEPY, 2500, SND_PURR, 0, 0);
    nudge(5, -2, 0.8f);
  } else if (streak >= 3 || (streak >= 2 && isBonded())) {
    say("Back: pet, head to tail (%d in a row) -> purr, heart eyes, tail wag", streak);
    react(FX_HEART, 3000, SND_PURR, wags(2), wagMs(350));
    nudge(7, -1, 1.2f);
  } else if (feel == F_LONELY) {
    say("Back: pet, head to tail -> purr, eyes light up (it missed you)");
    react(FX_HAPPY, 2500, SND_PURR, wags(1), wagMs(400));
    nudge(6, 0, 1.0f);
  } else {
    say("Back: pet, head to tail -> purr, content eyes");
    react(FX_CONTENT, 2500, SND_PURR, wags(1), wagMs(400));
    nudge(6, -2, 1.0f);
  }
  showChange(m0, e0, a0);
}

float holdM0 = 0, holdE0 = 0, holdA0 = 0;
bool holdPurr = false;
int holdFace = FX_CONTENT, holdFeel = F_NEUTRAL;
unsigned long holdStartMs = 0, holdNextWag = 0, holdNextNudge = 0;
void reactHoldStart(uint8_t mask, const char* who) {
  unsigned long now = millis();
  holdM0 = mood;
  holdE0 = energy;
  holdA0 = attachment;
  holdFeel = feel;
  holdStartMs = now;
  holdNextNudge = now + 1000;
  holdNextWag = now + 3000;
  if (pickedUp) {  // design: picked up wins over touch, so a hold now means it's in your arms
    holdPurr = attachment >= 40 || feel == F_LONELY;  // a lonely pet welcomes it even from a stranger
    holdFace = holdPurr ? FX_CONTENT : FX_ANNOYED;
    if (holdPurr) say("%s: held in your arms -> purrs while held", who);
    else say("%s: held in your arms -> squirms: grumble, annoyed eyes", who);
    react(holdFace, 0, holdPurr ? SND_PURR : SND_GRUMBLE, 0, 0);
    return;
  }
  if (mask & (1 << BELLY)) {  // cats guard their belly
    holdPurr = false;
    holdFace = FX_ANNOYED;
    holdNextWag = now + 1200;
    if (isBonded()) { say("%s: hold -> grumble, annoyed eyes (tolerates it)", who); react(FX_ANNOYED, 0, SND_GRUMBLE, 0, 0); }
    else { say("%s: hold -> hiss, annoyed eyes, tail swish", who); react(FX_ANNOYED, 0, SND_HISS, 2, 110); }
    return;
  }
  holdPurr = true;
  holdFace = isSleepy() ? FX_SLEEPY : mask == (1 << LSIDE) ? FX_LOOK_VR : mask == (1 << RSIDE) ? FX_LOOK_VL : FX_CONTENT;
  say("%s: hold -> purrs while held%s", who, isSleepy() ? ", dozes off" : "");
  react(holdFace, 0, SND_PURR, wags(1), wagMs(450));
}
void reactHoldTick() {
  unsigned long now = millis();
  if (holdFeel == F_LONELY && holdPurr && holdFace == FX_CONTENT && now - holdStartMs > 3000) {
    holdFace = FX_HEART;  // a lonely pet melts after a few seconds of attention
    setExpr(FX_HEART, 0);
  }
  if (faceIdle()) setExpr(holdFace, 0);
  if (holdPurr && audioIdle()) playSound(SND_PURR);  // keeps purring
  if ((long)(now - holdNextNudge) >= 0 && now - holdStartMs <= 15000) {  // every second held counts, up to 15 s
    holdNextNudge += 1000;
    if (holdPurr) nudge(1.0f, -0.5f, 0.15f);
    else nudge(-1.0f, 0.5f, -0.1f);
  }
  if ((long)(now - holdNextWag) >= 0) {
    holdNextWag = now + (holdPurr ? 3000 : 1200);
    if (!isSleepy()) wag(1, holdPurr ? 450 : 110, holdPurr ? 15 : 25);
  }
}
void reactHoldEnd(unsigned long dur) {
  if (holdPurr) {
    say("  let go after %.1f s -> mrrp, happy eyes", dur / 1000.0f);
    react(FX_HAPPY, 1200, SND_MRRP, 0, 0);
  } else {
    say("  let go after %.1f s", dur / 1000.0f);
    stopSound();
    releaseFace();
  }
  showChange(holdM0, holdE0, holdA0);
}
void reactHug() {
  float m0 = mood, e0 = energy, a0 = attachment;
  if (isBonded() || feel == F_HAPPY) { say("Left side + Right side: hug -> happy meow, heart eyes"); react(FX_HEART, 1500, SND_MEOW, 0, 0); nudge(4, 1, 1.0f); }
  else { say("Left side + Right side: hug -> surprised meow, wide eyes"); react(FX_SURPRISED, 1200, SND_MEOW, 0, 0); nudge(2, 2, 0.6f); }
  showChange(m0, e0, a0);
}
void onPickedUp(const char* cause) {
  pickedUp = true;
  pickedAt = millis();
  stillSince = 0;
  motionAbort("picked up");  // the wheels stop before anything else
  float m0 = mood, e0 = energy, a0 = attachment;
  if (isBonded()) { say("Picked up (%s) -> chirp, happy eyes (likes being held)", cause); react(FX_HAPPY, 1500, SND_CHIRP, 0, 0); nudge(2, 2, 0.3f); }
  else if (feel == F_LONELY) { say("Picked up (%s) -> meow, wide eyes (attention at last)", cause); react(FX_SURPRISED, 1500, SND_MEOW, 0, 0); nudge(4, 2, 0.4f); }
  else { say("Picked up (%s) -> squeak, surprised eyes", cause); react(FX_SURPRISED, 1500, SND_SQUEAK, 0, 0); nudge(-1, 3, 0); }
  showChange(m0, e0, a0);
}
void onPutDown(bool onSide) {
  pickedUp = false;
  netForwardCm = 0;  // a new spot: the 10 cm forward limit starts again from here
  say(onSide ? "Put down on its side -> mrrp, blink" : "Put down -> mrrp, blink");
  react(FX_BLINK, 250, SND_MRRP, 0, 0);
}

// ======================= idle behavior: how it acts on its own =======================
// Each mood has its own mix of eyes, sound, tail and movement (design: a different combination for happy, neutral
// and lonely). More energy makes it act more often.
void scheduleIdle() {
  long base = feel == F_HAPPY ? random(8000, 14000) : feel == F_NEUTRAL ? random(10000, 18000) : random(9000, 16000);
  nextIdleAt = millis() + (unsigned long)(base * (1.5f - energy / 100.0f));
}
// Rotates side to side three times and back to where it started, like it's asking for attention, then a sound.
bool attentionWiggle(float deg, int snd) {
  float d = arcCm(deg);
  Seg s[5] = {{d, -d}, {-2 * d, 2 * d}, {2 * d, -2 * d}, {-2 * d, 2 * d}, {d, -d}};
  return motionStart(s, 5, snd);
}
void idleTick() {
  unsigned long now = millis();
  if ((long)(now - nextIdleAt) < 0) return;
  if (pickedUp || sessOn || pendPad >= 0 || !faceIdle() || !audioIdle() || motionActive || tailBusy() || now - lastTouchAt < 4000) {
    nextIdleAt = now + 1000;
    return;
  }
  scheduleIdle();
  bool canMove = ENABLE_MOVEMENT && !movementFault;
  long r = random(100);
  if (isSleepy()) {
    say("(idle, sleepy) yawns, heavy eyes");
    react(FX_SLEEPY, 2500, SND_YAWN, 0, 0);
    return;
  }
  // About two thirds of its idle moments use the wheels. Asking for attention = turning side to side, then a sound.
  if (feel == F_HAPPY) {
    if (canMove && energy > 30 && r < 35 && attentionWiggle(15, SND_CHIRP)) {
      say("(idle, happy) wiggles side to side for attention, then a chirp");
      setExpr(FX_HAPPY, 2000);
      energy = clampf(energy - 1, 0, 100);
      return;
    }
    if (canMove && energy > 30 && r < 70) {
      float d = arcCm(10);
      Seg s[4] = {{d, -d}, {-2 * d, 2 * d}, {2 * d, -2 * d}, {-d, d}};
      if (motionStart(s, 4, SND_CHIRP)) {
        say("(idle, happy) happy wiggle, then a chirp");
        setExpr(FX_HAPPY, 2000);
        energy = clampf(energy - 1, 0, 100);
        return;
      }
    }
    if (r < 85) {
      say("(idle, happy) %s, happy eyes, quick tail wag", r % 2 ? "trill" : "chirp");
      react(FX_HAPPY, 1500, r % 2 ? SND_TRILL : SND_CHIRP, wags(3), wagMs(140));
    } else {
      say("(idle, happy) happy squint, quick tail wag");
      react(FX_HAPPY, 1800, -1, wags(3), wagMs(140));
    }
  } else if (feel == F_NEUTRAL) {
    if (canMove && energy > 30 && r < 35 && attentionWiggle(20, SND_MRRP)) {
      say("(idle, neutral) turns side to side asking for attention, then a mrrp");
      setExpr(r % 2 ? FX_LOOK_VL : FX_LOOK_VR, 1500);
      energy = clampf(energy - 1, 0, 100);
      return;
    }
    if (canMove && energy > 30 && r < 60) {
      float d = arcCm(15);
      Seg s[2] = {{-d, d}, {d, -d}};
      if (motionStart(s, 2, -1)) {
        say("(idle, neutral) turns to look around");
        setExpr(r % 2 ? FX_LOOK_VL : FX_LOOK_VR, 1500);
        energy = clampf(energy - 1, 0, 100);
        return;
      }
    }
    bool talk = r < 80;
    say("(idle, neutral) glances around%s, slow tail sway", talk ? ", soft mrrp" : "");
    react(r % 2 ? FX_LOOK_VL : FX_LOOK_VR, 1000, talk ? SND_MRRP : -1, wags(1), wagMs(450));
  } else {
    float room = MAX_FORWARD_CM - netForwardCm;
    if (canMove && energy > 20 && r < 40) {
      if (room >= 2) {
        float go = fminf(5.0f, room - 0.5f);
        Seg s[1] = {{go, go}};
        if (motionStart(s, 1, SND_SADMEOW)) {
          say("(idle, lonely) creeps %.1f cm forward looking for someone, then a sad meow", go);
          energy = clampf(energy - 1, 0, 100);
          return;
        }
      } else {
        float d = arcCm(20);
        Seg s[2] = {{d, -d}, {-d, d}};
        if (motionStart(s, 2, SND_SADMEOW)) {
          say("(idle, lonely) turns to search for someone (already 10 cm out), then a sad meow");
          energy = clampf(energy - 1, 0, 100);
          return;
        }
      }
    }
    if (canMove && energy > 20 && r < 75 && attentionWiggle(25, SND_MEOW)) {
      say("(idle, lonely) turns side to side asking for attention, then a meow");
      setExpr(FX_SAD, 2500);
      energy = clampf(energy - 1, 0, 100);
      return;
    }
    if (r < 90) {
      say("(idle, lonely) sad meow, droopy eyes, slow tail sway");
      react(FX_SAD, 2500, SND_SADMEOW, 0, 0);
    } else {
      say("(idle, lonely) sighs: droopy eyes, slow tail sway");
      react(FX_SAD, 2500, -1, 0, 0);
    }
    wag(1, 700, 12);
  }
}

// ======================= power: SW1, low battery, status =======================
// SW1 goes to the LTC2955. While it's on, a short press only pulls INT (GPIO 5) low; the firmware saves, then
// pulls KILL (GPIO 6) low when it's ready to lose power. Holding SW1 for about 5 s forces power off.
float batV = 0, batMin = 99, batMax = 0;
bool batPresent = false, batJudged = false;
unsigned long batWindowAt = 0, batLowSince = 0;
bool btnDown = false, btnDone = false;
unsigned long btnAt = 0, tFeel = 0, tStatus = 0;

void printStatus() {
  char bat[28];
  if (!batJudged) snprintf(bat, sizeof(bat), "checking");
  else if (batPresent) snprintf(bat, sizeof(bat), "%.2f V", batV);
  else snprintf(bat, sizeof(bat), "not connected");
  say("mood %d  energy %d  attachment %d | %s%s | %s | battery %s", (int)lroundf(mood), (int)lroundf(energy),
      (int)lroundf(attachment), FEEL_NAME[feel], isSleepy() ? ", sleepy" : "", pickedUp ? "picked up" : "on the table", bat);
}
void scheduleAfterWake() {
  unsigned long now = millis();
  lastTouchAt = now;
  tFeel = now;
  tStatus = now;
  scheduleIdle();
}
void greet() {
  feel = feelFor(mood, F_NEUTRAL);
  sleepyShown = isSleepy();
  releaseFace();
  playNow(SND_HELLO);
  setExpr(feel == F_LONELY ? FX_SAD : FX_HAPPY, 900);
  wag(2, wagMs(150), 25);
  scheduleAfterWake();
  printStatus();
}
void turnOff(const char* why) {
  say("%s: turning off", why);
  motionAbort("turning off");
  pendPad = -1;
  sessOn = sessHold = false;
  wagSteps = 0;
  saveState(why);  // first, so nothing is lost even if the power goes right away
  playNow(SND_BYE);
  setExpr(FX_SLEEPY, 0);
  delay(350);
  setExpr(FX_BLINK, 0);
  delay(300);
  waitAudio();
  servoUs(TAIL_CENTER_US);
  delay(250);
  servoOff();
  faceShow(FX_NONE);
  faceDisplay(false);
  faceDrawn = -1;
  motorsOff();
  digitalWrite(EN5_PIN, LOW);  // 5 V rail off (face, tail, wheels)
  petOn = false;
  if (CUT_POWER_ON_OFF) {
    say("Pulling KILL low to cut the power...");
    pinMode(PWR_KILL_PIN, OUTPUT);
    digitalWrite(PWR_KILL_PIN, LOW);
    delay(1500);
    pinMode(PWR_KILL_PIN, INPUT);
    say("Still powered (USB?), so this is a soft off. The power controller turned off too: press SW1 twice to turn on.");
  }
  say("Off. Press SW1 to turn it back on.");
}
void turnOn(const char* why) {
  say("%s: turning on", why);
  digitalWrite(EN5_PIN, HIGH);
  delay(30);
  faceInit();
  rtcCheck(false);
  restoreState();
  saveState("power on");
  touchCalibrate();
  servoUs(TAIL_CENTER_US);
  petOn = true;
  pickedUp = false;
  netForwardCm = 0;
  greet();
}
void togglePower(const char* src) {
  if (petOn) turnOff(src);
  else turnOn(src);
}
void powerButtonTick() {
  static bool armed = false;  // the press that turned it on may still be held at boot: wait for a release first
  bool low = digitalRead(PWR_INT_PIN) == LOW;
  if (!armed) { if (!low) armed = true; return; }
  if (!low) { btnDown = false; return; }
  if (!btnDown) { btnDown = true; btnDone = false; btnAt = millis(); return; }
  if (!btnDone && millis() - btnAt >= 20) {
    btnDone = true;
    togglePower("SW1");
  }
}
// VBAT_SENSE (GPIO 4) through the 1M / 1M divider. With no battery the charger's output wanders, so a reading only
// counts as a battery when it holds steady; then 10 s below LOW_BATTERY_V saves and turns it off (design).
void batteryTick() {  // every 250 ms
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(VBAT_PIN);
  float v = mv / 8.0f * 2.0f / 1000.0f;
  batV = batV > 0 ? 0.8f * batV + 0.2f * v : v;
  batMin = fminf(batMin, v);
  batMax = fmaxf(batMax, v);
  if (millis() - batWindowAt >= 10000) {
    batPresent = batMax - batMin < 0.25f && batMax > 2.8f;
    batJudged = true;
    batMin = 99;
    batMax = 0;
    batWindowAt = millis();
  }
  if (batPresent && batV < LOW_BATTERY_V) {
    if (!batLowSince) batLowSince = millis();
    else if (millis() - batLowSince > 10000) {
      batLowSince = 0;
      say("Battery low (%.2f V)", batV);
      turnOff("low battery");
    }
  } else {
    batLowSince = 0;
  }
}

// ======================= tests and commands =======================
const char* resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_EXT: return "reset pin";
    case ESP_RST_SW: return "software or upload";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "watchdog";
    case ESP_RST_BROWNOUT: return "brownout (3.3 V dipped)";
    default: return "other";
  }
}
void i2cScan() {
  char line[120];
  int len = snprintf(line, sizeof(line), "I2C:");
  bool any = false;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() != 0) continue;
    any = true;
    const char* n = a == FACE_ADDR ? "face" : a == RTC_ADDR ? "clock" : a == IMU_ADDR ? "motion sensor" : "?";
    len += snprintf(line + len, sizeof(line) - len, " 0x%02X (%s)", a, n);
    if (len > (int)sizeof(line) - 24) break;
  }
  say(any ? "%s" : "%s nothing answered", line);
}
void faceTest() {
  if (!faceOk) { say("Face: not found at 0x70, skipped"); return; }
  for (int e = 0; e < FX_GLYPH; e++) { say("  face: %s", EXPR_NAME[e]); setExpr(e, 600); delay(600); }
  releaseFace();
}
void soundTest() {
  if (!audioOk) { say("Sound: didn't start, skipped"); return; }
  for (int s = SND_MEOW; s <= SND_BYE; s++) { say("  sound: %s", SOUND_NAME[s]); playSound((uint8_t)s); waitAudio(); delay(250); }
}
void rawMotorCheck() {  // each wheel at full power for 0.12 s with no encoder check
  say("Motor check: each wheel spins 0.12 s at full power. Lift the cat first.");
  if (!countdown(2)) return;
  for (int w = 0; w < 2; w++) {
    Motor& m = w == 0 ? motL : motR;
    long l0 = encL, r0 = encR;
    digitalWrite(NSLEEP, HIGH);
    delay(2);
    motorDrive(m, MOTOR_FULL);
    delay(120);
    motorsBrake();
    delay(150);
    motorsOff();
    say("  %s motor ran: left encoder %+ld, right encoder %+ld", w == 0 ? "left" : "right", encL - l0, encR - r0);
    delay(500);
  }
  say("  Spun with 0 counts: encoder problem. Didn't spin: motor, cable or power problem.");
  say("  The other wheel's encoder counted: J8 and J9 are swapped.");
}
void driveTest() {
  say("Drive test: 5 cm forward, then back. Set it on the floor with room in front. Send x to stop.");
  if (!countdown(3)) return;
  movementFault = false;
  netForwardCm = 0;
  wagSteps = 0;  // the tail and wheels never move together, so settle the tail first
  servoUs(TAIL_CENTER_US);
  long l0 = encL, r0 = encR;
  Seg s[2] = {{5, 5}, {-5, -5}};
  if (!motionStart(s, 2, -1)) {
    say(pickedUp ? "  can't move: it's picked up. Set it down and wait a second." : "  can't move: ENABLE_MOVEMENT is false");
    return;
  }
  waitMotion();
  say("  left encoder %+ld, right encoder %+ld from the start (near 0 means it came back)", encL - l0, encR - r0);
  scheduleIdle();
}
void selfTest() {
  say("\n===== self-test =====");
  say("Face:");
  faceTest();
  say("Sounds:");
  soundTest();
  say("Tail: full sweep");
  tailSweep();
  driveTest();
  say("===== self-test done =====");
}
// The rest of a typed line after its command letter (the Serial Monitor sends the whole line at once), trimmed.
const char* readLine(char* out, int n) {
  int len = 0;
  unsigned long t0 = millis();
  while (millis() - t0 < 300) {
    if (!Serial.available()) continue;
    char ch = (char)Serial.read();
    if (ch == '\n' || ch == '\r') break;
    if (len < n - 1) out[len++] = ch;
  }
  while (len > 0 && out[len - 1] == ' ') len--;
  out[len] = 0;
  const char* p = out;
  while (*p == ' ') p++;
  return p;
}
void printHelp() {
  say("--- commands: type a letter in the Serial Monitor and press Enter ---");
  say("s status   v save now   k power button (same as SW1)   1 / 2 / 3 make it happy / neutral / lonely (demo)");
  say("r erase the saved state   c corrupt the newest save (tests the fallback copy)");
  say("t self-test   m motor check   d drive test   w tail sweep   f faces   a sounds   o face orientation");
  say("p touch presses on/off   n touch numbers once   z recalibrate touch   i motion sensor readout on/off");
  say("+ / - volume   q mute on/off   x stop moving   ? this list");
  say("T show the clock   T2026-12-04 15:30:00 set it   e30 pretend it was off 30 minutes (Eq. 3 demo)");
  say("b act out a backward pet (the whole reaction)");
}
void setDemoMood(float m) {
  float m0 = mood, e0 = energy, a0 = attachment;
  mood = m;
  say("Demo: mood set to %d", (int)m);
  showChange(m0, e0, a0);
}
void commands() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case '?': printHelp(); break;
    case 's': printStatus(); break;
    case 'v': saveState("command"); break;
    case 'k': togglePower("k command"); break;
    case '1': setDemoMood(80); break;
    case '2': setDemoMood(50); break;
    case '3': setDemoMood(20); break;
    case 'r':
      if (prefsOk) prefs.clear();
      saveSeq = 0;
      mood = MOOD_START;
      energy = ENERGY_START;
      attachment = ATTACH_START;
      savedMood = savedEnergy = savedAttach = -1;
      say("Saved state erased; mood %d, energy %d, attachment %d", (int)mood, (int)energy, (int)attachment);
      updateFeel();
      break;
    case 'c': corruptNewest(); break;
    case 'p': showPresses = !showPresses; say("touch press and release lines %s", showPresses ? "on" : "off"); break;
    case 'n': printTouchNumbers(); break;
    case 'z': touchCalibrate(); break;
    case 'i': imuShow = !imuShow; if (!imuOk) say("Motion sensor: not found"); break;
    case 't': selfTest(); break;
    case 'm': rawMotorCheck(); break;
    case 'd': driveTest(); break;
    case 'w': say("Tail sweep"); tailSweep(); break;
    case 'f': faceTest(); break;
    case 'a': soundTest(); break;
    case 'o':
      FACE_ORIENT = (FACE_ORIENT + 1) % 16;
      setExpr(FX_GLYPH, 10000);
      say("Face orientation %d. When the left eye shows L and the right eye R, both upright, set FACE_ORIENT = %d "
          "at the top of the sketch.", FACE_ORIENT, FACE_ORIENT);
      break;
    case 'q':
      muted = !muted;
      if (muted) say("Muted. Press q to turn the sound back on.");
      else say("Sound on, volume %d%%", (int)(volume * 100 + 0.5f));
      break;
    case '+': muted = false; volume = fminf(0.60f, volume + 0.05f); say("volume %d%%", (int)(volume * 100 + 0.5f)); playSound(SND_BEEP); break;
    case '-': muted = false; volume = fmaxf(0.05f, volume - 0.05f); say("volume %d%%", (int)(volume * 100 + 0.5f)); playSound(SND_BEEP); break;
    case 'T': {
      char buf[40];
      const char* rest = readLine(buf, sizeof(buf));
      if (*rest && !rtcSetByHand(rest)) { say("Clock: type it as T2026-12-04 15:30:00"); break; }
      char d[24];
      fmtClock(clockNow(), d, sizeof(d));
      say("Clock: %s%s%s", d, *rest ? " (set by hand)" : "", rtcTrusted ? "" : " (not trusted: it had stopped)");
      break;
    }
    case 'e': {
      char buf[16];
      long mins = atol(readLine(buf, sizeof(buf)));
      if (mins <= 0 || mins > 7 * 24 * 60) { say("Type e and the minutes off, like e30 (up to a week)"); break; }
      simulateOff((uint32_t)mins * 60);
      break;
    }
    case 'b': reactPet(-1, 0); break;
    case 'x': motionAbort("stopped by x"); wagSteps = 0; servoUs(TAIL_CENTER_US); stopSound(); say("stopped"); break;
    default: break;
  }
}
void offCommands() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'k') togglePower("k command");
  else if (c == '?' || c == 's') say("It's off. Press SW1 (or send k) to turn it on.");
}

// ======================= setup and loop =======================
void setup() {
  Serial.begin(115200);
  delay(1200);
  say("\nPurrceptron, built %s %s (last restart: %s)", __DATE__, __TIME__, resetName(esp_reset_reason()));
  pinMode(PWR_INT_PIN, INPUT_PULLUP);
  pinMode(PWR_KILL_PIN, INPUT);  // the board's pull-up holds KILL high, so the power stays on
  pinMode(EN5_PIN, OUTPUT);
  digitalWrite(EN5_PIN, HIGH);   // 5 V rail on
  pinMode(NSLEEP, OUTPUT);
  digitalWrite(NSLEEP, LOW);
  pwmAttach(AIN1, CH_AIN1, 20000, MOTOR_BITS);
  pwmAttach(AIN2, CH_AIN2, 20000, MOTOR_BITS);
  pwmAttach(BIN1, CH_BIN1, 20000, MOTOR_BITS);
  pwmAttach(BIN2, CH_BIN2, 20000, MOTOR_BITS);
  motorsOff();
  pwmAttach(SERVO_PIN, CH_SERVO, 50, 14);
  servoOff();  // no pulses until it's told where to go
  servoUs(TAIL_CENTER_US);
  pinMode(ENC_L_A, INPUT_PULLUP);
  pinMode(ENC_L_B, INPUT_PULLUP);
  pinMode(ENC_R_A, INPUT_PULLUP);
  pinMode(ENC_R_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_L_A), isrL, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_R_A), isrR, CHANGE);

  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  i2cScan();
  faceInit();
  say("Face: %s", faceOk ? "ready" : "not found at 0x70");
  if (!ENABLE_TAIL) say("Tail: off (ENABLE_TAIL = false), the servo stays limp");
  soundQ = xQueueCreate(4, sizeof(uint8_t));
  audioOk = audioBegin();
  if (audioOk) xTaskCreatePinnedToCore(audioTask, "audio", 6144, NULL, 2, NULL, 0);
  say("Sound: %s", audioOk ? "ready" : "FAILED to start");
  prefsOk = prefs.begin("purr", false);
  if (!prefsOk) say("Memory: flash storage didn't open, so nothing will be saved");
  rtcCheck(true);
  if (!rtcOk) bootUnix = buildTime();
  imuOk = imuInit();
  if (imuOk) {
    pinMode(IMU_INT_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(IMU_INT_PIN), imuIsr, RISING);
    say("Motion sensor: ready (%.0f g range)", imuRangeG);
  } else {
    say("Motion sensor: not found at 0x6A, so it can't tell when it's picked up");
  }
  touchCalibrate();
  restoreState();
  saveState("power on");
  printHelp();
  greet();
}

void loop() {
  static unsigned long t10 = 0, t50 = 0, t250 = 0, tImu = 0;
  powerButtonTick();
  if (!petOn) {
    offCommands();
    delay(5);
    return;
  }
  unsigned long now = millis();
  if (imuIrqFlag) {  // the motion sensor's interrupt: if the wheels are turning and it's being lifted, stop now
    imuIrqFlag = false;
    if (motionActive && liftCue()) motionAbort("motion sensor interrupt: lifted");
  }
  if (now - t10 >= 10) {
    t10 = now;
    touchUpdate();
    gestureUpdate();
    imuTick();
    motionTick();
  }
  if (now - t50 >= 50) { t50 = now; faceTick(); }
  tailUpdate();
  if (now - t250 >= 250) { t250 = now; batteryTick(); }
  if (!petOn) return;  // the battery check may have just turned it off
  if (now - tFeel >= 1000) {
    float dt = (now - tFeel) / 1000.0f;
    tFeel = now;
    feelingsTick(dt > 2 ? 2 : dt);
    checkpointTick();
  }
  idleTick();
  if (now - tStatus >= STATUS_EVERY_MS) { tStatus = now; printStatus(); }
  if (imuShow && now - tImu >= 250) { tImu = now; printImu(); }
  commands();
}
