#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <MQTT.h>
#include "gizli.h"
#include <Wire.h>
#include <Adafruit_SHT31.h>

const char MQTT_SUNUCU[] = "h226a182.aka.us-east-1.emqxsl.com";
const int MQTT_PORT = 8883;

const int GAZ_PIN = 34;
const int SU_PIN = 25;
const int BUZZER_PIN = 26;
const int MPU_ADRES = 0x68;
const int SU_VAR_DURUMU = HIGH;
const unsigned long GONDERIM_ARALIGI = 5000;

const char KOK_SERTIFIKA[] = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)EOF";

WiFiClientSecure ag;
MQTTClient mqtt(256);
Adafruit_SHT31 sht31 = Adafruit_SHT31();

float enBuyukSarsinti = 0;
float normalIvme = 1.0;
unsigned long sonGonderim = 0;

void mesajGeldi(String &konu, String &mesaj) {
  Serial.print("Mesaj geldi: ");
  Serial.print(konu);
  Serial.print(" -> ");
  Serial.println(mesaj);

  if (mesaj == "ses") {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);
    digitalWrite(BUZZER_PIN, LOW);
  }
}

void wifiBaglan() {
  Serial.print("Wi-Fi'ye baglaniyor");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Wi-Fi tamam. IP: ");
  Serial.println(WiFi.localIP());
}

void mqttBaglan() {
  Serial.print("MQTT'ye baglaniyor");
  while (!mqtt.connect("kutu1-esp32", MQTT_KULLANICI, MQTT_SIFRE)) {
    Serial.print(" hata=");
    Serial.print(mqtt.lastError());
    Serial.print(" kod=");
    Serial.print(mqtt.returnCode());
    delay(2000);
    if (WiFi.status() != WL_CONNECTED) {
      wifiBaglan();
    }
  }
  Serial.println();
  Serial.println("MQTT tamam.");
  mqtt.publish("evim/kutu1/durum", "cevrimici", true, 1);
  mqtt.subscribe("evim/kutu1/komut", 1);
}

void mpuBaslat() {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission();
}

int16_t ikiBaytOku() {
  int yuksek = Wire.read();
  int dusuk = Wire.read();
  return (int16_t)((yuksek << 8) | dusuk);
}

float toplamIvmeOku() {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  if (Wire.requestFrom(MPU_ADRES, 6) != 6) {
    return normalIvme;
  }
  float ax = ikiBaytOku() / 16384.0;
  float ay = ikiBaytOku() / 16384.0;
  float az = ikiBaytOku() / 16384.0;
  return sqrt(ax * ax + ay * ay + az * az);
}

void mpuKalibreEt() {
  float toplam = 0;
  for (int i = 0; i < 100; i++) {
    toplam += toplamIvmeOku();
    delay(10);
  }
  normalIvme = toplam / 100;
  Serial.print("Normal ivme: ");
  Serial.println(normalIvme, 3);
}

float sarsintiOku() {
  return fabs(toplamIvmeOku() - normalIvme);
}

void sensorleriGonder() {
  float sicaklik = sht31.readTemperature();
  float nem = sht31.readHumidity();
  if (isnan(sicaklik) || isnan(nem)) {
    Serial.println("SHT31 okunamadi, bu tur atlandi.");
    return;
  }

  float gaz = analogReadMilliVolts(GAZ_PIN) * 2 / 1000.0;
  int su = (digitalRead(SU_PIN) == SU_VAR_DURUMU) ? 1 : 0;

  char mesaj[160];
  snprintf(mesaj, sizeof(mesaj),
           "{\"sarsinti\":%.3f,\"sicaklik\":%.1f,\"nem\":%.0f,\"gaz\":%.2f,\"su\":%d}",
           enBuyukSarsinti, sicaklik, nem, gaz, su);

  mqtt.publish("evim/kutu1/sensor", mesaj, true, 0);
  Serial.print("Gonderildi: ");
  Serial.println(mesaj);

  enBuyukSarsinti = 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(SU_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);
  mpuBaslat();
  delay(100);
  mpuKalibreEt();
  if (!sht31.begin(0x44)) {
    Serial.println("SHT31 bulunamadi!");
  }

  wifiBaglan();

  ag.setCACert(KOK_SERTIFIKA);
  mqtt.begin(MQTT_SUNUCU, MQTT_PORT, ag);
  mqtt.onMessage(mesajGeldi);
  mqtt.setWill("evim/kutu1/durum", "cevrimdisi", true, 1);

  mqttBaglan();
}

void loop() {
  mqtt.loop();
  if (!mqtt.connected()) {
    mqttBaglan();
  }

  float sarsinti = sarsintiOku();
  if (sarsinti > enBuyukSarsinti) {
    enBuyukSarsinti = sarsinti;
  }

  if (millis() - sonGonderim > GONDERIM_ARALIGI) {
    sonGonderim = millis();
    sensorleriGonder();
  }

  delay(20);
}
