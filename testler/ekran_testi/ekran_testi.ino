#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 ekran(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);
  ekran.setTextSize(2);
  ekran.setCursor(0, 0);
  ekran.println("Merhaba!");
  ekran.setTextSize(1);
  ekran.println();
  ekran.println("Evim Guvenli mi?");
  ekran.println("Ekran testi tamam.");
  ekran.display();

  Serial.println("Ekrana yazi gonderildi.");
}

void loop() {
}
