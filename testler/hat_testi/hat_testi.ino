const int SDA_PIN = 21;
const int SCL_PIN = 22;
const int PROB_PIN = 34;

void setup() {
  Serial.begin(115200);
  pinMode(SDA_PIN, OUTPUT);
  pinMode(SCL_PIN, OUTPUT);
  Serial.println("Hat testi basliyor. Prob kablosunu sirayla hatlara degdir.");
}

void loop() {
  digitalWrite(SDA_PIN, LOW);
  digitalWrite(SCL_PIN, HIGH);
  delay(1000);
  Serial.print("Desen 1 (21=0V, 22=3.3V)  prob: ");
  Serial.print(analogReadMilliVolts(PROB_PIN));
  Serial.println(" mV");
  delay(1000);

  digitalWrite(SDA_PIN, HIGH);
  digitalWrite(SCL_PIN, LOW);
  delay(1000);
  Serial.print("Desen 2 (21=3.3V, 22=0V)  prob: ");
  Serial.print(analogReadMilliVolts(PROB_PIN));
  Serial.println(" mV");
  delay(1000);
}
