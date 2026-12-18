const int MQ5_PIN = 34;

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  Serial.println("MQ-5 testi. Sensor isinirken ilk dakikalarda degerler oynar.");
}

void loop() {
  int ham = analogRead(MQ5_PIN);
  int pinMilivolt = analogReadMilliVolts(MQ5_PIN);
  float sensorVolt = pinMilivolt * 2 / 1000.0;

  Serial.print("Ham deger: ");
  Serial.print(ham);
  Serial.print("   Pindeki voltaj: ");
  Serial.print(pinMilivolt);
  Serial.print(" mV   Sensor cikisi: ");
  Serial.print(sensorVolt, 2);
  Serial.println(" V");

  delay(1000);
}
