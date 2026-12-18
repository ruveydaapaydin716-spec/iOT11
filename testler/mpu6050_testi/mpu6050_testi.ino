#include <Wire.h>

const int MPU_ADRES = 0x68;

float ax, ay, az;

bool mpuBaslat() {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(0x6B);
  Wire.write(0x00);
  return Wire.endTransmission() == 0;
}

int16_t ikiBaytOku() {
  int yuksek = Wire.read();
  int dusuk = Wire.read();
  return (int16_t)((yuksek << 8) | dusuk);
}

void ivmeOku() {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADRES, 6);
  ax = ikiBaytOku() / 16384.0;
  ay = ikiBaytOku() / 16384.0;
  az = ikiBaytOku() / 16384.0;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!mpuBaslat()) {
    Serial.println("MPU6050 bulunamadi! Kablolari kontrol et.");
    while (true) {
      delay(1000);
    }
  }
  Serial.println("MPU6050 hazir.");
}

void loop() {
  ivmeOku();

  float toplam = sqrt(ax * ax + ay * ay + az * az);
  float sarsinti = fabs(toplam - 1.0);
  float egim = acos(constrain(az / toplam, -1.0, 1.0)) * 180.0 / PI;

  Serial.print("x: ");
  Serial.print(ax, 2);
  Serial.print("  y: ");
  Serial.print(ay, 2);
  Serial.print("  z: ");
  Serial.print(az, 2);
  Serial.print("  | toplam: ");
  Serial.print(toplam, 3);
  Serial.print(" g  sarsinti: ");
  Serial.print(sarsinti, 3);
  Serial.print(" g  egim: ");
  Serial.print(egim, 1);
  Serial.println(" derece");

  delay(200);
}
