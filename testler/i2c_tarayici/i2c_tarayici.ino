#include <Wire.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(21, 22);
  Serial.println("I2C taramasi basliyor...");
}

void loop() {
  int bulunan = 0;

  for (int adres = 1; adres < 127; adres++) {
    Wire.beginTransmission(adres);
    int sonuc = Wire.endTransmission();
    if (sonuc == 0) {
      Serial.print("Cihaz bulundu: 0x");
      Serial.println(adres, HEX);
      bulunan++;
    }
  }

  Serial.print("Toplam cihaz sayisi: ");
  Serial.println(bulunan);
  Serial.println("--------------------");
  delay(5000);
}
