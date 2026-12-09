// Purrceptron bring-up: I2C scan, IMU and RTC check, battery voltage
// Arduino IDE settings: ESP32S3 Dev Module, Flash Size 16MB, PSRAM Disabled,
// USB Mode "Hardware CDC and JTAG", USB CDC On Boot "Enabled"
// Open Serial Monitor at 115200 baud.

#include <Wire.h>

const int SDA_PIN  = 1;   // IO1
const int SCL_PIN  = 2;   // IO2
const int VBAT_PIN = 4;   // IO4, 1M/1M divider from BAT

const char* nameFor(uint8_t a) {
  switch (a) {
    case 0x68: return "DS3231 RTC";
    case 0x6A: return "LSM6DSO IMU";
    case 0x70: return "Face (HT16K33)";
    default:   return "unknown";
  }
}

// Returns 0xFF if the device does not answer
uint8_t readReg(uint8_t addr, uint8_t reg) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0xFF;
  if (Wire.requestFrom(addr, (uint8_t)1) != 1) return 0xFF;
  return Wire.read();
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) {}
  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  Serial.println("Purrceptron I2C bring-up");
}

void loop() {
  Serial.println("\n--- I2C scan ---");
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("0x%02X  %s\n", a, nameFor(a));
      found++;
    }
  }
  if (found == 0) Serial.println("Nothing found. Check 3.3 V, R16/R17 pull-ups, and U8.");

  uint8_t who = readReg(0x6A, 0x0F);
  Serial.printf("IMU WHO_AM_I: 0x%02X (expect 0x6C)\n", who);

  uint8_t sec = readReg(0x68, 0x00);
  if (sec != 0xFF) {
    Serial.printf("RTC seconds: %02d (should change every scan)\n",
                  ((sec >> 4) & 0x07) * 10 + (sec & 0x0F));
  } else {
    Serial.println("RTC not answering");
  }

  uint32_t mv = analogReadMilliVolts(VBAT_PIN) * 2;
  Serial.printf("Battery: %.2f V\n", mv / 1000.0);

  delay(2000);
}
