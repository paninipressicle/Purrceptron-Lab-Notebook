// pcb_power_test.ino
// Bring-up test for U2 (LTC2955 power button controller) and U4 (TPS61023 5 V boost).
// Use the same board settings as your other Purrceptron sketches (USB CDC On Boot enabled).
// Open the Serial Monitor at 115200 and send:
//   5  toggle EN5 (GPIO46): turns the 5 V boost on or off
//   k  pulse KILL (GPIO6) low for 100 ms: tells U2 to turn EN_3V3 off
//   ?  print the current pin states
// Button presses that U2 reports on INT (GPIO5) print automatically.

const int PWR_INT_PIN  = 5;   // U2 INT: goes low when SW1 is pressed while on (R7 pull-up)
const int PWR_KILL_PIN = 6;   // U2 KILL: low turns EN_3V3 off (R8 pulls it high)
const int EN5_PIN      = 46;  // U4 EN: high turns the 5 V rail on (R11 pulls it low)

bool en5On = false;

void printStatus() {
  Serial.printf("EN5 %s | KILL %s | INT %s\n",
                en5On ? "HIGH (5 V on)" : "LOW (5 V off)",
                digitalRead(PWR_KILL_PIN) ? "high" : "LOW",
                digitalRead(PWR_INT_PIN) ? "high" : "LOW");
}

void setup() {
  pinMode(PWR_INT_PIN, INPUT);
  pinMode(PWR_KILL_PIN, INPUT);   // let R8 hold KILL high, same as normal operation
  pinMode(EN5_PIN, OUTPUT);
  digitalWrite(EN5_PIN, LOW);     // start with the 5 V boost off

  Serial.begin(115200);
  delay(1500);
  Serial.println("Power test ready: 5 = toggle 5 V boost, k = KILL pulse, ? = status");
  printStatus();
}

void loop() {
  static int lastInt = HIGH;
  static unsigned long intLowAt = 0;

  int intNow = digitalRead(PWR_INT_PIN);
  if (intNow != lastInt) {
    if (intNow == LOW) {
      intLowAt = millis();
      Serial.println("INT went low: U2 saw a button press");
    } else {
      Serial.printf("INT back high after %lu ms\n", millis() - intLowAt);
    }
    lastInt = intNow;
  }

  if (Serial.available()) {
    char c = Serial.read();
    if (c == '5') {
      en5On = !en5On;
      digitalWrite(EN5_PIN, en5On ? HIGH : LOW);
      printStatus();
    } else if (c == 'k' || c == 'K') {
      pinMode(PWR_KILL_PIN, OUTPUT);
      digitalWrite(PWR_KILL_PIN, LOW);
      delay(100);
      pinMode(PWR_KILL_PIN, INPUT);
      Serial.println("KILL pulsed low: EN at U2 pin 7 should now read 0 V");
    } else if (c == '?') {
      printStatus();
    }
  }
}
