const int BUZZER_PIN = 26;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("Buzzer testi basliyor.");
}

void loop() {
  digitalWrite(BUZZER_PIN, HIGH);
  Serial.println("Ses: ACIK");
  delay(500);

  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("Ses: kapali");
  delay(1500);
}
