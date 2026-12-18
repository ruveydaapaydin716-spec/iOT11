#include <Wire.h>
#include <Adafruit_SHT31.h>

Adafruit_SHT31 sht31 = Adafruit_SHT31();

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!sht31.begin(0x44)) {
    Serial.println("SHT31 bulunamadi! Kablolari ve adresi kontrol et.");
    while (true) {
      delay(1000);
    }
  }
  Serial.println("SHT31 hazir.");
}

void loop() {
  float sicaklik = sht31.readTemperature();
  float nem = sht31.readHumidity();

  if (isnan(sicaklik) || isnan(nem)) {
    Serial.println("Okuma hatasi!");
  } else {
    Serial.print("Sicaklik: ");
    Serial.print(sicaklik, 1);
    Serial.print(" C   Nem: ");
    Serial.print(nem, 1);
    Serial.println(" %");
  }

  delay(2000);
}
