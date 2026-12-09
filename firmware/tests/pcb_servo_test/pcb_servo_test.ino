// Purrceptron PCB bring-up: tail servo sweep on J7.
// Servo signal: GPIO3 -> R28 (1k) -> J7 pin 3. EN5 (GPIO46) is driven high to match the real firmware;
// with U4 not fitted, the 5 V rail comes from a bench supply on TP4/TP5 instead.
//
// Arduino IDE settings for the PCB:
//   Board: ESP32S3 Dev Module, Flash Size: 16MB, PSRAM: Disabled,
//   USB Mode: Hardware CDC and JTAG, USB CDC On Boot: Enabled.
//
// Serial Monitor at 115200. Type:  s = sweep   c = center   l = left   r = right

const int SERVO_PIN = 3;
const int EN5_PIN = 46;
const int SERVO_HZ = 50;
const int SERVO_BITS = 14;          // 0..16383 over 20 ms
const int MIN_US = 1000, MAX_US = 2000, CENTER_US = 1500;

bool sweeping = true;

uint32_t usToDuty(int us) {
  return (uint32_t)((uint64_t)us * ((1UL << SERVO_BITS) - 1) / (1000000UL / SERVO_HZ));
}

void servoWriteUs(int us) {
  us = constrain(us, MIN_US, MAX_US);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(SERVO_PIN, usToDuty(us));
#else
  ledcWrite(0, usToDuty(us));
#endif
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);         // don't stall if no Serial Monitor is open
#endif
  delay(500);
  pinMode(EN5_PIN, OUTPUT);
  digitalWrite(EN5_PIN, HIGH);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(SERVO_PIN, SERVO_HZ, SERVO_BITS);
#else
  ledcSetup(0, SERVO_HZ, SERVO_BITS);
  ledcAttachPin(SERVO_PIN, 0);
#endif
  servoWriteUs(CENTER_US);
  Serial.println("PCB servo test: GPIO3, 50 Hz. s = sweep, c = center, l = left, r = right");
}

void loop() {
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch == 's') { sweeping = true;  Serial.println("sweep"); }
    if (ch == 'c') { sweeping = false; servoWriteUs(CENTER_US); Serial.println("center 1500 us"); }
    if (ch == 'l') { sweeping = false; servoWriteUs(MIN_US);    Serial.println("left 1000 us"); }
    if (ch == 'r') { sweeping = false; servoWriteUs(MAX_US);    Serial.println("right 2000 us"); }
  }
  if (sweeping) {
    static int us = CENTER_US, step = 20;
    static uint32_t last = 0, lastPrint = 0;
    if (millis() - last >= 20) {
      last = millis();
      us += step;
      if (us >= MAX_US || us <= MIN_US) step = -step;
      servoWriteUs(us);
    }
    if (millis() - lastPrint >= 1000) { lastPrint = millis(); Serial.printf("sweeping, pulse %d us\n", us); }
  }
}
