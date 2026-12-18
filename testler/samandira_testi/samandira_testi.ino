const int SU_PIN = 25;

void setup() {
  Serial.begin(115200);
  pinMode(SU_PIN, INPUT_PULLUP);
  Serial.println("Samandira testi.");
}

void loop() {
  int durum = digitalRead(SU_PIN);

  Serial.print("Samandira: ");
  if (durum == LOW) {
    Serial.println("KAPALI (devre tamam)");
  } else {
    Serial.println("ACIK (devre kopuk)");
  }

  delay(500);
}
