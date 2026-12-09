// motor_spin: bare motor test. Full power, short bursts, no encoder checks, no safety logic.
// Lift the cat so the wheels are off the table. Serial Monitor at 115200 baud.

const int AIN1 = 21, AIN2 = 47, BIN1 = 48, BIN2 = 38, NSLEEP = 45;
const int ENC_L_A = 39, ENC_L_B = 40, ENC_R_A = 41, ENC_R_B = 42;
const int BURST_MS = 300;

void allLow() {
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);
}

void burst(int hiPin, int loPin, const char* what) {
  Serial.printf("%s for %d ms... ", what, BURST_MS);
  digitalWrite(NSLEEP, HIGH);   // wake the DRV8833
  delay(2);
  digitalWrite(loPin, LOW);
  digitalWrite(hiPin, HIGH);    // full power one way
  delay(BURST_MS);
  digitalWrite(loPin, HIGH);    // both high = brake
  delay(100);
  allLow();
  digitalWrite(NSLEEP, LOW);
  Serial.println("done");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(NSLEEP, OUTPUT);
  digitalWrite(NSLEEP, LOW);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  allLow();
  pinMode(ENC_L_A, INPUT_PULLUP);
  pinMode(ENC_L_B, INPUT_PULLUP);
  pinMode(ENC_R_A, INPUT_PULLUP);
  pinMode(ENC_R_B, INPUT_PULLUP);
  Serial.println("Motor spin test. Lift the cat so the wheels are off the table.");
  Serial.println("1 = left one way   2 = left other way   3 = right one way   4 = right other way");
  Serial.println("e = show raw encoder pins on/off (turn a wheel by hand: the 0s and 1s should flip)");
}

void loop() {
  static bool showEnc = false;
  static unsigned long t = 0;
  if (showEnc && millis() - t > 150) {
    t = millis();
    Serial.printf("left A %d B %d | right A %d B %d\n", digitalRead(ENC_L_A), digitalRead(ENC_L_B),
                  digitalRead(ENC_R_A), digitalRead(ENC_R_B));
  }
  if (!Serial.available()) return;
  switch (Serial.read()) {
    case '1': burst(AIN1, AIN2, "left one way"); break;
    case '2': burst(AIN2, AIN1, "left other way"); break;
    case '3': burst(BIN1, BIN2, "right one way"); break;
    case '4': burst(BIN2, BIN1, "right other way"); break;
    case 'e': showEnc = !showEnc; break;
    default: break;
  }
}
