// led_test: checks the LED face (Adafruit 16x8 1.2" backpack, HT16K33) on J5.
// Talks to the HT16K33 directly, so no libraries are needed.
// Serial Monitor at 115200 baud. Send "?" for the command list.

#include <Wire.h>

const int SDA_PIN = 1, SCL_PIN = 2;   // ESP32 side of the PCA9306 level shifter
const uint8_t ADDR = 0x70;            // backpack default (no address jumpers bridged)

uint16_t fb[8];       // 8 rows of 16 bits, one bit per LED, across both matrices
uint8_t bright = 4;   // 0 to 15
uint8_t blinkMode = 0;
bool found = false;

bool cmd(uint8_t c) {
  Wire.beginTransmission(ADDR);
  Wire.write(c);
  return Wire.endTransmission() == 0;
}
bool show() {
  Wire.beginTransmission(ADDR);
  Wire.write((uint8_t)0x00);
  for (int i = 0; i < 8; i++) {
    Wire.write((uint8_t)(fb[i] & 0xFF));
    Wire.write((uint8_t)(fb[i] >> 8));
  }
  bool ok = Wire.endTransmission() == 0;
  if (!ok) Serial.println("write failed: the backpack stopped answering");
  return ok;
}
void fill(uint16_t v) { for (int i = 0; i < 8; i++) fb[i] = v; }
void setPixel(int x, int y) { if (x >= 0 && x < 16 && y >= 0 && y < 8) fb[y] |= (uint16_t)(1u << x); }

const char* deviceName(uint8_t a) {
  if (a == ADDR) return "LED face";
  if (a == 0x68) return "RTC (DS3231)";
  return "other device";
}
void scan() {
  Serial.println("I2C scan:");
  found = false;
  int n = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  0x%02X  %s\n", a, deviceName(a));
      if (a == ADDR) found = true;
      n++;
    }
  }
  if (n == 0) Serial.println("  nothing answered");
  if (!found) Serial.println("LED face NOT found at 0x70. Check the 4 wires to J5 and that TP4 reads 5 V.");
}
bool initFace() {
  bool ok = cmd(0x21) && cmd(0x81 | (blinkMode << 1)) && cmd(0xE0 | bright);
  Serial.println(ok ? "LED face ready" : "LED face did not accept setup commands");
  return ok;
}

void allOn() { fill(0xFFFF); show(); Serial.println("all on"); }
void allOff() { fill(0); show(); Serial.println("all off"); }
void checker() {
  for (int y = 0; y < 8; y++) fb[y] = (y % 2) ? 0xAAAA : 0x5555;
  show();
  Serial.println("checkerboard");
}
void rowScan() {
  Serial.println("lighting each of the 8 lines in turn");
  for (int y = 0; y < 8; y++) { fill(0); fb[y] = 0xFFFF; show(); delay(300); }
  allOff();
}
void colScan() {
  Serial.println("lighting each of the 16 columns in turn (first matrix, then second)");
  for (int x = 0; x < 16; x++) {
    fill(0);
    for (int y = 0; y < 8; y++) setPixel(x, y);
    show();
    delay(200);
  }
  allOff();
}
void walk() {
  Serial.println("walking every LED one at a time (about 5 s); watch for any that skip");
  for (int y = 0; y < 8; y++)
    for (int x = 0; x < 16; x++) { fill(0); setPixel(x, y); show(); delay(40); }
  allOff();
}
void eyes() {
  // a round eye in each 8x8 half; shape survives any rotation of the matrices
  const uint8_t eye[8] = {0x3C, 0x7E, 0xFF, 0xE7, 0xE7, 0xFF, 0x7E, 0x3C};
  for (int y = 0; y < 8; y++) fb[y] = (uint16_t)eye[y] | ((uint16_t)eye[y] << 8);
  show();
  Serial.println("eyes");
}

void printHelp() {
  Serial.println("a = all on   o = all off   c = checkerboard   e = eyes");
  Serial.println("r = line scan   k = column scan   w = walk every LED");
  Serial.println("+ / - = brightness   b = blink mode   i = rescan I2C   ? = this list");
  Serial.printf("brightness %d of 15 | blink mode %d | face %s\n", bright, blinkMode, found ? "found" : "NOT found");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  Serial.println("LED face test");
  scan();
  if (found && initFace()) {
    allOn();
    delay(1000);
    eyes();
  }
  printHelp();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '\n' || c == '\r') return;
  if (c == 'i') { scan(); if (found) initFace(); return; }
  if (c == '?') { printHelp(); return; }
  if (!found) { Serial.println("LED face not found; fix the wiring and send i"); return; }
  switch (c) {
    case 'a': allOn(); break;
    case 'o': allOff(); break;
    case 'c': checker(); break;
    case 'e': eyes(); break;
    case 'r': rowScan(); break;
    case 'k': colScan(); break;
    case 'w': walk(); break;
    case '+': if (bright < 15) bright++; cmd(0xE0 | bright); Serial.printf("brightness %d\n", bright); break;
    case '-': if (bright > 0) bright--; cmd(0xE0 | bright); Serial.printf("brightness %d\n", bright); break;
    case 'b': blinkMode = (blinkMode + 1) % 4; cmd(0x81 | (blinkMode << 1));
              Serial.printf("blink mode %d (0 off, 1 fast, 2 medium, 3 slow)\n", blinkMode); break;
    default: break;
  }
}
