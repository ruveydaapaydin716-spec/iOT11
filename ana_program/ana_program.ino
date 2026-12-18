#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <MQTT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_SHT31.h>
#include <UniversalTelegramBot.h>
#include <HTTPClient.h>

#include "gizli.h"

const char MQTT_SUNUCU[] = "h226a182.aka.us-east-1.emqxsl.com";
const int MQTT_PORT = 8883;

const int GAZ_PIN = 34;
const int SU_PIN = 25;
const int BUZZER_PIN = 26;
const int BUTON_PIN = 27;
const int MPU_ADRES = 0x68;
const int SU_VAR_DURUMU = HIGH;

const float ESIK_EN_AZ = 0.05;
const float ESIK_EN_COK = 2.00;
const float GAZ_ESIGI = 3.5;
const unsigned long GAZ_ISINMA_SURESI = 60000;
const unsigned long SAKINLESME_SURESI = 10000;
const unsigned long GONDERIM_ARALIGI = 5000;
const unsigned long THINGSPEAK_ARALIGI = 20000;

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
Adafruit_SSD1306 ekran(128, 64, &Wire, -1);
Adafruit_SHT31 sht31 = Adafruit_SHT31();
WiFiClientSecure telegramAg;
UniversalTelegramBot bot(BOT_TOKEN, telegramAg);

enum Durum { NORMAL, SARSINTI, ALARM };
Durum durum = NORMAL;
const char *alarmNedeni = "";
const char *sonKontrol = "yok";
bool susturuldu = false;

float sicaklik = 0;
float nem = 0;
float gaz = 0;
int su = 0;
float normalIvme = 1.0;
float sarsinti = 0;
float sarsintiEsigi = 0.20;
float enBuyukSarsinti = 0;
float tsEnBuyukSarsinti = 0;

char bekleyenOlay[100];
bool olayBekliyor = false;
char bekleyenTelegram[200];
bool telegramBekliyor = false;
char gelenKomut[32];
bool komutGeldi = false;
bool ilkBaglantiOldu = false;
bool oncekiButon = false;
bool buzzerAcik = false;

unsigned long sonSarsintiZamani = 0;
unsigned long sonOkuma = 0;
unsigned long sonGonderim = 0;
unsigned long sonEkran = 0;
unsigned long sonBip = 0;
unsigned long sonBaglantiDenemesi = 0;
unsigned long sonThingSpeak = 0;

void mesajGeldi(String &konu, String &mesaj) {
  Serial.print("Komut geldi: ");
  Serial.println(mesaj);
  mesaj.trim();
  mesaj.replace("\"", "'");
  mesaj.replace("\\", "/");
  strncpy(gelenKomut, mesaj.c_str(), sizeof(gelenKomut) - 1);
  gelenKomut[sizeof(gelenKomut) - 1] = '\0';
  komutGeldi = true;
}

void telegramGonder(const char *metin) {
  Serial.print("TELEGRAM: ");
  Serial.println(metin);
  if (WiFi.status() == WL_CONNECTED && bot.sendMessage(CHAT_ID, metin, "")) {
    Serial.println("Telegram mesaji gitti.");
  } else {
    strncpy(bekleyenTelegram, metin, sizeof(bekleyenTelegram) - 1);
    bekleyenTelegram[sizeof(bekleyenTelegram) - 1] = '\0';
    telegramBekliyor = true;
    Serial.println("Telegram gonderilemedi, internet gelince denenecek.");
  }
}

void baglantiyiKoru() {
  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }
  if (millis() - sonBaglantiDenemesi < 15000) {
    return;
  }
  sonBaglantiDenemesi = millis();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("Wi-Fi yok (durum=");
    Serial.print(WiFi.status());
    Serial.println("), yeniden deneniyor...");
    WiFi.disconnect();
    WiFi.begin(WIFI_ADI, WIFI_SIFRE);
    return;
  }

  Serial.print("MQTT'ye baglaniyor... ");
  if (mqtt.connect("kutu1-esp32", MQTT_KULLANICI, MQTT_SIFRE)) {
    Serial.println("tamam.");
    mqtt.publish("evim/kutu1/durum", "cevrimici", true, 1);
    mqtt.subscribe("evim/kutu1/komut", 1);
    if (olayBekliyor) {
      mqtt.publish("evim/kutu1/olay", bekleyenOlay, true, 1);
      olayBekliyor = false;
      Serial.println("Bekleyen olay gonderildi.");
    }
    if (telegramBekliyor) {
      char kopya[200];
      strcpy(kopya, bekleyenTelegram);
      telegramBekliyor = false;
      telegramGonder(kopya);
    }
    if (!ilkBaglantiOldu) {
      ilkBaglantiOldu = true;
      telegramGonder("Kutu 1 çalışmaya başladı ve internete bağlandı.");
    }
  } else {
    Serial.print("olmadi, hata=");
    Serial.println(mqtt.lastError());
  }
}

void agTara() {
  Serial.println("Cevredeki Wi-Fi aglari:");
  int sayi = WiFi.scanNetworks();
  for (int i = 0; i < sayi; i++) {
    Serial.print("  ");
    Serial.print(WiFi.SSID(i));
    Serial.print("  (guc: ");
    Serial.print(WiFi.RSSI(i));
    Serial.println(")");
  }
  if (sayi == 0) {
    Serial.println("  Hic ag bulunamadi!");
  }
  Serial.print("Aranan ag: ");
  Serial.println(WIFI_ADI);
}

void olayGonder(const char *olay, const char *detay) {
  char mesaj[100];
  snprintf(mesaj, sizeof(mesaj), "{\"olay\":\"%s\",\"detay\":\"%s\"}", olay, detay);
  Serial.print("OLAY: ");
  Serial.println(mesaj);

  if (mqtt.connected()) {
    mqtt.publish("evim/kutu1/olay", mesaj, true, 1);
  } else {
    strcpy(bekleyenOlay, mesaj);
    olayBekliyor = true;
  }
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

void sensorleriOku() {
  float t = sht31.readTemperature();
  float h = sht31.readHumidity();
  if (!isnan(t) && !isnan(h)) {
    sicaklik = t;
    nem = h;
  }
  gaz = analogReadMilliVolts(GAZ_PIN) * 2 / 1000.0;
  su = (digitalRead(SU_PIN) == SU_VAR_DURUMU) ? 1 : 0;
}

void cevapGonder(const char *komut, const char *sonuc) {
  char mesaj[120];
  snprintf(mesaj, sizeof(mesaj), "{\"komut\":\"%s\",\"sonuc\":\"%s\"}", komut, sonuc);
  mqtt.publish("evim/kutu1/cevap", mesaj, false, 1);
  Serial.print("CEVAP: ");
  Serial.println(mesaj);
}

void sensorleriGonder() {
  if (!mqtt.connected()) {
    return;
  }
  char mesaj[160];
  snprintf(mesaj, sizeof(mesaj),
           "{\"sarsinti\":%.3f,\"sicaklik\":%.1f,\"nem\":%.0f,\"gaz\":%.2f,\"su\":%d,\"hal\":%d,\"esik\":%.2f}",
           enBuyukSarsinti, sicaklik, nem, gaz, su, (int)durum, sarsintiEsigi);
  mqtt.publish("evim/kutu1/sensor", mesaj, true, 0);
  enBuyukSarsinti = 0;
}

void thingSpeakGonder() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }
  char adres[300];
  snprintf(adres, sizeof(adres),
           "http://api.thingspeak.com/update?api_key=%s&field1=%.1f&field2=%.0f&field3=%.2f&field4=%.3f&field5=%d&field6=%d&field7=%d&field8=%lu",
           THINGSPEAK_KEY, sicaklik, nem, gaz, tsEnBuyukSarsinti, su, (int)durum, (int)WiFi.RSSI(), millis() / 60000);

  HTTPClient http;
  http.setConnectTimeout(3000);
  http.setTimeout(3000);
  http.begin(adres);
  int kod = http.GET();
  String cevap = http.getString();
  http.end();

  Serial.print("ThingSpeak: kod=");
  Serial.print(kod);
  Serial.print(" kayit=");
  Serial.println(cevap);
  tsEnBuyukSarsinti = 0;
}

bool tehlikeVar() {
  if (su == 1) {
    alarmNedeni = "SU";
    return true;
  }
  if (millis() > GAZ_ISINMA_SURESI && gaz > GAZ_ESIGI) {
    alarmNedeni = "GAZ";
    return true;
  }
  return false;
}

void komutIsle() {
  if (!komutGeldi) {
    return;
  }
  komutGeldi = false;
  String komut = gelenKomut;

  if (komut.length() == 0 || komut.length() > 20) {
    cevapGonder("?", "gecersiz komut");
  } else if (komut == "ses") {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);
    digitalWrite(BUZZER_PIN, LOW);
    cevapGonder("ses", "buzzer calindi");
  } else if (komut == "sus") {
    susturuldu = true;
    cevapGonder("sus", durum == NORMAL ? "zaten alarm yok" : "alarm susturuldu");
  } else if (komut == "durum") {
    sensorleriGonder();
    cevapGonder("durum", "olcumler gonderildi");
  } else if (komut == "test") {
    cevapGonder("test", "telegram mesaji gonderiliyor");
    telegramGonder("🔔 Test: Kutu 1 Telegram mesajı gönderebiliyor.");
  } else if (komut.startsWith("esik:")) {
    float yeni = komut.substring(5).toFloat();
    if (yeni >= ESIK_EN_AZ && yeni <= ESIK_EN_COK) {
      sarsintiEsigi = yeni;
      char sonuc[40];
      snprintf(sonuc, sizeof(sonuc), "esik %.2f g yapildi", yeni);
      cevapGonder("esik", sonuc);
    } else {
      cevapGonder("esik", "gecersiz deger, 0.05 ile 2.00 arasi olmali");
    }
  } else {
    cevapGonder(komut.c_str(), "bilinmeyen komut");
  }
}

void tehlikeBildir() {
  char metin[200];
  if (strcmp(alarmNedeni, "GAZ") == 0) {
    snprintf(metin, sizeof(metin),
             "🚨 TEHLİKE: GAZ algılandı (%.2f V)! Elektrik düğmelerine dokunmayın, pencereleri açın, evden çıkın ve dışarıdan 187'yi arayın.",
             gaz);
  } else {
    snprintf(metin, sizeof(metin),
             "🚨 TEHLİKE: SU BASKINI algılandı! Ana su vanasını kapatın, elektrikli cihazlardan uzak durun.");
  }
  telegramGonder(metin);
}

void durumuGuncelle() {
  char metin[200];
  if (durum == NORMAL) {
    if (sarsinti > sarsintiEsigi) {
      durum = SARSINTI;
      susturuldu = false;
      sonSarsintiZamani = millis();
      char detay[16];
      snprintf(detay, sizeof(detay), "%.2f g", sarsinti);
      olayGonder("sarsinti", detay);
      snprintf(metin, sizeof(metin),
               "⚠️ SARSINTI algılandı (%.2f g). Sarsıntı bitince ev kontrol edilecek.", sarsinti);
      telegramGonder(metin);
    } else if (tehlikeVar()) {
      durum = ALARM;
      susturuldu = false;
      olayGonder("tehlike", alarmNedeni);
      tehlikeBildir();
    }
  } else if (durum == SARSINTI) {
    if (sarsinti > sarsintiEsigi) {
      sonSarsintiZamani = millis();
    }
    if (tehlikeVar()) {
      durum = ALARM;
      susturuldu = false;
      sonKontrol = alarmNedeni;
      olayGonder("tehlike", alarmNedeni);
      tehlikeBildir();
    } else if (millis() - sonSarsintiZamani > SAKINLESME_SURESI) {
      durum = NORMAL;
      sonKontrol = "GUVENLI";
      olayGonder("kontrol", "guvenli");
      snprintf(metin, sizeof(metin),
               "✅ Sarsıntı bitti. Ev kontrolü: GÜVENLİ. Gaz normal (%.2f V), su yok, sıcaklık %.1f °C.",
               gaz, sicaklik);
      telegramGonder(metin);
    }
  } else if (durum == ALARM) {
    if (!tehlikeVar()) {
      durum = NORMAL;
      olayGonder("tehlike_bitti", "");
      telegramGonder("Tehlike geçti, değerler normale döndü.");
    }
  }
}

void butonKontrol() {
  bool basili = (digitalRead(BUTON_PIN) == LOW);
  if (basili && !oncekiButon) {
    susturuldu = true;
    if (mqtt.connected()) {
      mqtt.publish("evim/kutu1/iyiyim", "evdekiler iyi", false, 1);
    }
    Serial.println("Butona basildi: iyiyim gonderildi.");
    telegramGonder("💚 Evdekiler iyi: kutunun butonuna basıldı.");
  }
  oncekiButon = basili;
}

void buzzerGuncelle() {
  bool otmeli = (durum != NORMAL) && !susturuldu;
  if (!otmeli) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerAcik = false;
    return;
  }
  if (millis() - sonBip > 300) {
    sonBip = millis();
    buzzerAcik = !buzzerAcik;
    digitalWrite(BUZZER_PIN, buzzerAcik ? HIGH : LOW);
  }
}

void ekranGuncelle() {
  char satir[24];
  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);

  ekran.setTextSize(2);
  ekran.setCursor(0, 0);
  if (durum == NORMAL) {
    ekran.println("NORMAL");
  } else if (durum == SARSINTI) {
    ekran.println("SARSINTI!");
  } else {
    ekran.println("TEHLIKE!");
  }

  ekran.setTextSize(1);
  ekran.setCursor(0, 18);
  if (durum == ALARM) {
    snprintf(satir, sizeof(satir), "Neden: %s", alarmNedeni);
  } else if (durum == SARSINTI) {
    snprintf(satir, sizeof(satir), "Sakinlesme bekleniyor");
  } else {
    snprintf(satir, sizeof(satir), "Kontrol: %s", sonKontrol);
  }
  ekran.println(satir);

  ekran.setCursor(0, 30);
  snprintf(satir, sizeof(satir), "T:%.1fC  Nem:%%%.0f", sicaklik, nem);
  ekran.println(satir);

  ekran.setCursor(0, 40);
  snprintf(satir, sizeof(satir), "Gaz:%.2fV  Su:%s", gaz, su ? "VAR" : "yok");
  ekran.println(satir);

  ekran.setCursor(0, 50);
  snprintf(satir, sizeof(satir), "Sars:%.3f  %s", sarsinti, mqtt.connected() ? "NET" : "---");
  ekran.println(satir);

  ekran.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(SU_PIN, INPUT_PULLUP);
  pinMode(BUTON_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);
  if (!ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Ekran bulunamadi!");
  }
  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);
  ekran.setTextSize(1);
  ekran.setCursor(0, 0);
  ekran.println("Evim Guvenli mi?");
  ekran.println();
  ekran.println("Baslatiliyor...");
  ekran.println("Kutuyu oynatma.");
  ekran.display();

  mpuBaslat();
  delay(100);
  mpuKalibreEt();
  if (!sht31.begin(0x44)) {
    Serial.println("SHT31 bulunamadi!");
  }

  WiFi.mode(WIFI_STA);
  agTara();
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);

  ag.setCACert(KOK_SERTIFIKA);
  telegramAg.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  mqtt.begin(MQTT_SUNUCU, MQTT_PORT, ag);
  mqtt.onMessage(mesajGeldi);
  mqtt.setWill("evim/kutu1/durum", "cevrimdisi", true, 1);
}

void loop() {
  baglantiyiKoru();

  komutIsle();

  sarsinti = sarsintiOku();
  if (sarsinti > enBuyukSarsinti) {
    enBuyukSarsinti = sarsinti;
  }
  if (sarsinti > tsEnBuyukSarsinti) {
    tsEnBuyukSarsinti = sarsinti;
  }

  if (millis() - sonOkuma > 1000) {
    sonOkuma = millis();
    sensorleriOku();
  }

  durumuGuncelle();
  butonKontrol();
  buzzerGuncelle();

  if (millis() - sonEkran > 500) {
    sonEkran = millis();
    ekranGuncelle();
  }

  if (millis() - sonGonderim > GONDERIM_ARALIGI) {
    sonGonderim = millis();
    sensorleriGonder();
  }

  if (millis() - sonThingSpeak > THINGSPEAK_ARALIGI) {
    sonThingSpeak = millis();
    thingSpeakGonder();
  }

  delay(20);
}
