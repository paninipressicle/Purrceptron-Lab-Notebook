// en5_pin_test.ino
// Toggles EN5 (GPIO46) between high and low every 3 seconds and prints
// what the pin actually reads back.
// Use the same board settings as pcb_power_test (USB CDC On Boot: Enabled).
// Leave the servo unplugged. With the meter (black probe on TP5), check
// U4 pin 2, R11's right pad and TP4 during a HIGH phase and a LOW phase.

const int EN5_PIN = 46;   // ESP32 pad 16 -> U4 pin 2 (EN) and R11 (100k pull-down)

void setup() {
  Serial.begin(115200);
  pinMode(EN5_PIN, OUTPUT);   // on the ESP32 core, OUTPUT also lets digitalRead see the pin
  digitalWrite(EN5_PIN, LOW);
  delay(1500);
  Serial.println("EN5 pin test: toggles every 3 s");
}

void loop() {
  static bool high = false;
  high = !high;
  digitalWrite(EN5_PIN, high ? HIGH : LOW);
  delay(50);
  Serial.printf("EN5 set %s, pin reads %s\n",
                high ? "HIGH" : "LOW",
                digitalRead(EN5_PIN) ? "HIGH" : "LOW");
  delay(2950);
}
