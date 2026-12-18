# Evim Güvenli mi? — Sarsıntı sonrası ev güvenlik kutusu

ESP32 tabanlı bir IoT kutusu. Sarsıntıyı (deprem) algılar, sarsıntı bitince evi gaz kaçağı ve su baskını için kontrol eder, sonucu ekranda gösterir, buzzer ile uyarır ve internet üzerinden bildirir.

- **Algılama:** MPU6050 (ivme), MQ-5 (gaz), şamandıralı seviye anahtarı (su), SHT31 (sıcaklık-nem)
- **İletişim:** MQTT (EMQX Serverless, TLS), Telegram bot, ThingSpeak (HTTP)
- **İşleme:** ESP32 üzerinde durum makinesi (NORMAL → SARSINTI → kontrol → GÜVENLİ / TEHLİKE)
- **Sunum ve kontrol:** Web dashboard (bu depodaki `index.html`), OLED ekran, Telegram mesajları, ThingSpeak grafikleri

Bütün ölçümler gerçek donanımla yapılır. Testlerde deprem masayı sarsarak, gaz kaçağı **sönük** bir çakmağın bütan gazıyla, su baskını şamandırayı kaldırarak canlandırılır.

## Klasörler

| Yol | İçerik |
|---|---|
| `ana_program/` | Kutunun asıl programı (`ana_program.ino`) ve şifre şablonu (`gizli_ornek.h`) |
| `index.html` | Web dashboard. GitHub Pages ile yayınlanır. |
| `testler/` | Donanımı adım adım doğrulamak için kullanılan test programları |
| `.gitignore` | `gizli.h` dosyalarının GitHub'a yüklenmesini engeller |

## Donanım ve bağlantılar

| Parça | Bağlantı | Not |
|---|---|---|
| ESP32 WROOM-32D (CP2102) | USB ile beslenir | Kart seçimi: **ESP32 Dev Module** |
| Breadboard + şeritleri | 3V3 → + şeridi, GND → − şeridi | 5V hiçbir şeride gitmez |
| OLED ekran SSD1306 (I2C 0x3C) | VCC → +, GND → −, SDA → GPIO21, SCL → GPIO22 | |
| MPU6050 (I2C 0x68) | VCC → +, GND → −, SDA → GPIO21, SCL → GPIO22 | Açılışta kendini kalibre eder |
| SHT31 (I2C 0x44) | VIN → +, GND → −, SDA → GPIO21, SCL → GPIO22 | |
| MQ-5 gaz sensörü | VCC → ESP32 5V/VIN, GND → ESP32 GND, AO → 10 kΩ → **GPIO34** → 10 kΩ → GND | Gerilim bölücü 5 V'u 2,5 V'a indirir |
| Şamandıralı seviye anahtarı | Bir ucu GPIO25, diğer ucu GND | `INPUT_PULLUP`; su varken anahtar açılır (HIGH) |
| Aktif buzzer | Uzun ayak → GPIO26, kısa ayak → − şeridi | |
| Panel butonu (2 uçlu) | Bir ucu GPIO27, diğer ucu GND | `INPUT_PULLUP`; "Evdekiler iyi" ve alarm susturma |

## MQTT konuları

| Konu | Yön | İçerik | QoS / retained |
|---|---|---|---|
| `evim/kutu1/durum` | Kutu → | `cevrimici` / `cevrimdisi` (LWT) | 1 / evet |
| `evim/kutu1/sensor` | Kutu → | `{"sarsinti","sicaklik","nem","gaz","su","hal","esik"}` her 5 sn | 0 / evet |
| `evim/kutu1/olay` | Kutu → | `{"olay":"sarsinti|tehlike|kontrol|tehlike_bitti","detay":...}` | 1 / evet |
| `evim/kutu1/iyiyim` | Kutu → | `evdekiler iyi` (butona basılınca) | 1 / hayır |
| `evim/kutu1/cevap` | Kutu → | `{"komut":...,"sonuc":...}` her komuta cevap | 1 / hayır |
| `evim/kutu1/komut` | → Kutu | Aşağıdaki komutlar | 1 / hayır |

## Komutlar (dashboard'dan gönderilir)

| Komut | Etkisi |
|---|---|
| `sus` | Çalan alarmın sesini susturur |
| `ses` | Buzzer'ı 0,3 sn öttürür (uzaktan test) |
| `durum` | Kutu ölçümleri hemen gönderir |
| `test` | Kutu Telegram'a deneme mesajı gönderir |
| `esik:0.30` | Sarsıntı eşiğini değiştirir (0,05–2,00 g arası; dışındaki değer reddedilir) |
| Başka bir şey | Kutu `bilinmeyen komut` diye cevap verir, hiçbir şey yapmaz |

## Kurulum

1. **Arduino IDE** → Kart Yöneticisi → **esp32 by Espressif Systems**. Kart: **ESP32 Dev Module**.
2. Kütüphane Yöneticisi'nden kur: **Adafruit SSD1306**, **Adafruit GFX**, **Adafruit SHT31**, **MQTT** (Joel Gaehwiler), **UniversalTelegramBot** (Brian Lough), **ArduinoJson** (Benoit Blanchon).
3. `ana_program/gizli_ornek.h` dosyasını aynı klasöre **`gizli.h`** adıyla kopyala ve içini doldur: Wi-Fi adı ve şifresi, EMQX `kutu1` şifresi, Telegram bot token ve chat ID, ThingSpeak Write API Key.
4. `ana_program.ino`'yu aç ve yükle. Açılışta "Kutuyu oynatma" yazarken kutuya dokunma (sarsıntı sensörü kendini ayarlıyor).

## Dashboard'u yayınlama (GitHub Pages)

1. Bu depoyu GitHub'a yükle (`gizli.h` dosyaları `.gitignore` sayesinde yüklenmez).
2. Depo → **Settings → Pages** → Source: **Deploy from a branch**, Branch: **main**, klasör: **/ (root)** → **Save**.
3. Birkaç dakika sonra dashboard `https://KULLANICI_ADIN.github.io/DEPO_ADI/` adresinde açılır.
4. Giriş ekranına EMQX'te dashboard için açılan kullanıcının adını ve şifresini yaz. Şifre sayfanın kodunda yoktur; tarayıcıda hiçbir yere kaydedilmez.

## Güvenlik ve kararlılık

- **Şifreli bağlantılar:** MQTT TLS (8883) ve WSS (8084) üzerinden, sunucu sertifikası doğrulanarak; Telegram HTTPS ile.
- **Kimlik bilgileri:** Her istemcinin ayrı EMQX kullanıcısı var (`kutu1`, dashboard kullanıcısı, `bilgisayar`). Şifreler `gizli.h` dosyasında, GitHub'a yüklenmez.
- **İnternet kesilirse:** Kutu algılamaya ve yerel alarma devam eder; her 15 sn'de bir yeniden bağlanmayı dener. Son olayı ve son Telegram mesajını saklar, bağlantı gelince gönderir. Broker kutunun koptuğunu LWT ile (`cevrimdisi`) duyurur.
- **Hatalı veri:** SHT31 okunamazsa son geçerli değer korunur; MPU6050'den eksik veri gelirse o ölçüm sarsıntı sayılmaz; gaz alarmı açılıştan sonraki 60 sn ısınma süresinde verilmez. Dashboard bozuk JSON'u yok sayar ve günlüğe yazar; 15 sn'den uzun süre veri gelmezse uyarır.
- **Hatalı komut:** Kutu 20 karakterden uzun, boş ya da tanımsız komutları uygulamaz ve `cevap` konusunda nedenini bildirir. Eşik değeri aralık dışındaysa reddedilir. Dashboard da aralık dışı eşiği göndermeden önce engeller.
- **Bilinen sınırlar:** ThingSpeak isteği HTTP ile gidiyor (Write API Key şifresiz yol alır). Çevrimdışıyken sadece son olay saklanır.

## Test programları (önerilen sıra)

`i2c_tarayici` → `hat_testi` → `ekran_testi` → `mpu6050_testi` → `sht31_testi` → `mq5_testi` → `samandira_testi` → `buzzer_testi` → `mqtt_ilk_test` → `mqtt_sensorler` → `ana_program`

MQTT test programları da `gizli.h` ister: Klasördeki `gizli_ornek.h`'yi `gizli.h` adıyla kopyalayıp doldur.
