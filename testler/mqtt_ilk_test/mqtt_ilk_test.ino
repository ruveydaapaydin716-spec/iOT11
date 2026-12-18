#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <MQTT.h>
#include "gizli.h"

// ===== SADECE BU 4 SATIRI DEGISTIR =====
const char MQTT_SUNUCU[] = "h226a182.aka.us-east-1.emqxsl.com";
// =======================================

const int MQTT_PORT = 8883;
const int BUZZER_PIN = 26;

WiFiClientSecure ag;
MQTTClient mqtt(256);

unsigned long sonGonderim = 0;
int sayac = 0;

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
  }
  Serial.println();
  Serial.println("MQTT tamam.");
  mqtt.publish("evim/kutu1/durum", "cevrimici", true, 1);
  mqtt.subscribe("evim/kutu1/komut", 1);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  wifiBaglan();

  // TEST: Sertifika kontrolu gecici olarak kapali.
  ag.setInsecure();

  mqtt.begin(MQTT_SUNUCU, MQTT_PORT, ag);
  mqtt.onMessage(mesajGeldi);
  mqtt.setWill("evim/kutu1/durum", "cevrimdisi", true, 1);

  mqttBaglan();
}

void loop() {
  mqtt.loop();
  delay(10);

  if (!mqtt.connected()) {
    mqttBaglan();
  }

  if (millis() - sonGonderim > 5000) {
    sonGonderim = millis();
    sayac++;
    String mesaj = "merhaba " + String(sayac);
    mqtt.publish("evim/kutu1/test", mesaj, false, 1);
    Serial.print("Gonderildi: ");
    Serial.println(mesaj);
  }
}
