// servo_test.ino (v2)
// Tail servo load test for the Purrceptron PCB.
// Holds the 5 V rail on (EN5, GPIO46) and sweeps the servo on J7 (SERVO_PWM, GPIO3).
// Use the same board settings as pcb_power_test (USB CDC On Boot: Enabled).
// Serial Monitor at 115200:
//   s  stop or resume the sweep
//   c  center the servo and stop
//   5  turn the 5 V rail off or on
//   ?  print status
// At startup it prints why the ESP32 last restarted. Every sweep prints a count and
// what the EN5 pin actually reads. If "Servo test ready" keeps reappearing, the ESP32
// is resetting, and the restart reason says why.

#include "esp_system.h"   // esp_reset_reason()

const int SERVO_PIN = 3;     // SERVO_PWM -> R28 -> J7 pin 3
const int EN5_PIN   = 46;    // U4 enable: high turns the 5 V rail on (R11 pulls it low)

const int PWM_FREQ  = 50;    // servos expect one pulse every 20 ms
const int PWM_BITS  = 14;    // 16384 steps per 20 ms
const int MIN_US    = 1000;  // sweep limits, about 45 degrees each side of center
const int MAX_US    = 2000;  // widen toward 600 and 2400 if the tail has room
const int STEP_US   = 10;
const int STEP_MS   = 10;    // 1000 us of travel takes about 1 s

bool sweeping = true;
bool en5On = true;
int pulseUs = 1500;
int dir = 1;
int sweeps = 0;

const char* resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "power-on";
    case ESP_RST_EXT:      return "reset pin";
    case ESP_RST_SW:       return "software or upload";
    case ESP_RST_PANIC:    return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "watchdog";
    case ESP_RST_BROWNOUT: return "brownout (3.3 V dipped)";
    default:               return "other";
  }
}

void setEn5(bool on) {
  pinMode(EN5_PIN, OUTPUT);            // re-applied every time, in case anything changed the pin
  digitalWrite(EN5_PIN, on ? HIGH : LOW);
}

const char* en5Reads() {
  return digitalRead(EN5_PIN) ? "HIGH" : "LOW";
}

void writePulse(int us) {
  uint32_t duty = (uint32_t)us * ((1UL << PWM_BITS) - 1) / 20000UL;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(SERVO_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

void printStatus() {
  Serial.printf("5 V %s (EN5 pin reads %s) | sweep %s | pulse %d us\n",
                en5On ? "ON" : "OFF", en5Reads(),
                sweeping ? "running" : "stopped", pulseUs);
}

void setup() {
  Serial.begin(115200);

  setEn5(true);                  // 5 V rail on first
  delay(500);                    // give U4 time to settle before the servo loads it

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(SERVO_PIN, PWM_FREQ, PWM_BITS);
#else
  ledcSetup(0, PWM_FREQ, PWM_BITS);
  ledcAttachPin(SERVO_PIN, 0);
#endif
  writePulse(pulseUs);           // start at center

  delay(1500);
  Serial.printf("Servo test ready (last restart: %s, code %d)\n",
                resetName(esp_reset_reason()), (int)esp_reset_reason());
  Serial.println("s = stop/resume, c = center, 5 = 5 V on/off, ? = status");
  printStatus();
}

void loop() {
  static unsigned long lastStep = 0;
  static unsigned long lastHold = 0;

  // Keep EN5 where it should be, once a second.
  if (millis() - lastHold >= 1000) {
    lastHold = millis();
    setEn5(en5On);
  }

  if (sweeping && en5On && millis() - lastStep >= STEP_MS) {
    lastStep = millis();
    pulseUs += dir * STEP_US;
    if (pulseUs >= MAX_US) {
      pulseUs = MAX_US;
      dir = -1;
      Serial.printf("sweep %d (EN5 pin reads %s)\n", ++sweeps, en5Reads());
    }
    if (pulseUs <= MIN_US) {
      pulseUs = MIN_US;
      dir = 1;
    }
    writePulse(pulseUs);
  }

  if (Serial.available()) {
    char c = Serial.read();
    if (c == 's' || c == 'S') {
      sweeping = !sweeping;
      printStatus();
    } else if (c == 'c' || c == 'C') {
      sweeping = false;
      pulseUs = 1500;
      writePulse(pulseUs);
      printStatus();
    } else if (c == '5') {
      en5On = !en5On;
      setEn5(en5On);
      printStatus();
    } else if (c == '?') {
      printStatus();
    }
  }
}
