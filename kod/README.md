# Gömülü Yazılım — RSU (ESP32) ve OBU (NodeMCU)

Bu klasör, **Altyapı Destekli Akıllı Sollama Sistemi (V2I)** projesinin yol kenarı birimi (**RSU — ESP32 DevKit V1**) ve ambulans içi birimi (**OBU — NodeMCU ESP8266**) için geliştirilmiş modüler, kesme (ISR) tabanlı ve bloklamasız (*non-blocking*) Arduino C/C++ kaynak kodlarını içerir.

Ayrıntılı algoritma, MQTT sözleşmesi ve mobil uygulama entegrasyonu için: [04_Yazilim_Karar_Motoru_ve_IoT_Haberlesmesi.pdf](../docs/04_Yazilim_Karar_Motoru_ve_IoT_Haberlesmesi.pdf) · [Devre Şemaları](../devre/README.md) · [Ana README](../README.md)

---

## 1. Klasör Yapısı

> **Arduino IDE Notu:** Arduino IDE, `.ino` dosyası ile bulunduğu klasörün adının birebir aynı olmasını ister; `rsu-esp32-code/` ve `ambulance-nodemcu-code/` klasör adlarını değiştirmeyin.

```text
kod/
├── rsu-esp32-code/                  # Yol kenarı birimi (ESP32 DevKit V1 — 14 dosya)
│   ├── rsu-esp32-code.ino           # Yüksek seviye setup() ve non-blocking loop() orkestrasyonu
│   ├── ayarlar.h                    # Pin haritası, pist geometrisi, ölçek, eşik ve zaman aşımları
│   ├── gizli_ayarlar.h              # Wi-Fi, MQTT broker modu (TCP/TLS) ve topic öneki şablonu
│   ├── veri_tipleri.h               # Tüm struct, enum ve ret nedeni bitmask tanımları
│   ├── sensor_kapilari.h / .cpp     # IR-1..IR-5 & Hall ISR kesmeleri, debounce, hız kapıları, sayaç, Y_B(t)
│   ├── sollama_motoru.h / .cpp      # Donanımdan bağımsız 4 katmanlı saf karar motoru (Kinematik + TTC)
│   ├── istatistik_yoneticisi.h/.cpp # Günlük trafik/hız/ret sayaçları ve ESP32 NVS kalıcı depolama
│   ├── mqtt_yoneticisi.h / .cpp     # Non-blocking Wi-Fi + çift mod MQTT, LWT, heartbeat ve kısmi JSON cmd
│   └── seri_komutlar.h / .cpp       # 115200 baud olay odaklı Seri Monitör arayüzü ve test komutları
│
└── ambulance-nodemcu-code/          # Ambulans içi birim (NodeMCU ESP8266 — 7 dosya)
    ├── ambulance-nodemcu-code.ino   # Ana döngü, fail-safe karar değerlendirme ve LED sürüşü
    ├── ayarlar.h                    # D1/D2 LED pinleri ve fail-safe zaman aşımı sabitleri
    ├── gizli_ayarlar.h              # Wi-Fi, MQTT broker modu (TCP/TLS) ve topic öneki şablonu
    ├── led_kontrol.h / .cpp         # Sabit Yeşil, Sabit Kırmızı ve Bağlanıyor (yanıp sönen Kırmızı)
    └── mqtt_istemci.h / .cpp        # status (LWT) + decision aboneliği, heartbeat ve seq kurtarma
```

---

## 2. RSU Yazılımı (`rsu-esp32-code/`)

RSU yazılımı tek sorumluluk ilkesine göre ayrılmış modüllerden oluşur; tüm ağ, zamanlayıcı ve sensör işlemleri `delay()` kullanmadan non-blocking biçimde çalışır.

### Temel Özellikler ve Kalibre Edilmiş Parametreler

* **Kesme (ISR) Tabanlı Hız Ölçümü ve Gövde Boşluğu Filtresi:** `IR-1..IR-5` ve `Hall` düşen kenar kesmeleri `micros()` ile yakalanır. Oyuncak araçların tekerlek/cam boşluklarından kaynaklanan çift sayımı önlemek için her IR kanalında kesintisiz **`80 ms` HIGH** şartı ve **`250 ms`** kilitleme (*lockout*) uygulanır.
* **Canlı Yol Durumu ve Aktif Ambulans Modu:** Sistem boşta iken `CANLI_BEKLEME` modunda nominal hızla (`30,0 cm/s` ≈ `69 km/h`) yolu izler. Ambulans `Hall (17 cm) → IR-1 (20 cm) → IR-2 (30 cm)` kapısından geçtiğinde gerçek hızı `12 sn` boyunca (veya bölge boşalana dek) `AKTIF_AMBULANS` modunda devreye girer.
* **Ölçek Kalibrasyonu:** `1:32` fiziksel uzunluk ölçeği ve `2,0×` zaman ölçeği (`1 cm/s = 2,304 km/h`) ile masaüstü itme hızları `90 km/h` yol hız sınırına kalibre edilmiştir.
* **4 Katmanlı Saf Karar Motoru ([sollama_motoru.cpp](rsu-esp32-code/sollama_motoru.cpp)):**
  1. **Mobil / Seri Acil Yasak** → `MANUEL_ACIL_YASAK`
  2. **Sollama Bölgesi Konvoy Doluluğu (`IR-2 +1` / `IR-3 −1`, varsayılan `≥ 3`)** → `KONVOY_DOLU`
  3. **Hız Farkı (`Δv_min = 2,0 cm/s`) ve Hibrit Viraj Sınırı (`105 cm` planlama + `IR-3`/`105 cm` girişinde `4,5 sn` yasak)** → `HIZ_FARKI_YETERSIZ`, `VIRAJ_MESAFESI_YETERSIZ`
  4. **Karşı Şerit (`IR-5` anında fail-safe, `IR-4` sonrası canlı `Y_B(t)` ve `TTC ≥ 1,10 · t_sollama`)** → `KARSI_ARAC_YAKLASIYOR`, `KARSI_ARAC_TEHLIKESI`
* **Kalıcı İstatistikler (NVS):** Sağ/karşı şerit geçişleri, ambulans sayısı, ortalama/maksimum hız ve ret nedeni dağılımı flash ömrünü korumak için 15 sn aralıklarla ESP32 NVS (`Preferences`) belleğine yazılır.

### Seri Monitör Komutları (`115200 baud`)

RSU varsayılan olarak gürültüsüz, olay odaklı kısa log modunda çalışır. Seri Monitör üzerinden aşağıdaki komutlar kullanılabilir:

| Komut | Açıklama |
| :--- | :--- |
| `durum` / `istatistik` / `yardim` | Anlık yol-karar özeti, NVS büyük veri istatistikleri veya komut listesi |
| `manuel ac` / `manuel kapat` | Acil durum sollama yasağını uzaktan/yerelden açar veya kapatır |
| `sifirla` / `istatistik sifirla` | Konvoy bölge sayacını (`0`) veya kalıcı NVS istatistiklerini sıfırlar |
| `k <deger>` / `maks <sayi>` | Güvenlik katsayısını (`0.50–5.00`) veya konvoy limitini (`1–10`) değiştirir |
| `detay ac` / `detay kapat` | `IR-1` tetikleri ve kinematik ara değer (`vA`, `tSol`, `Ybitis`) loglarını açar |
| `oto ac` / `oto kapat` | 2 sn periyodik durum özetini açar veya kapatır |
| `sim ambulans/ondeki/karsi <cm/s>` | Fiziksel sensör olmadan karar motoru testi için hız simülasyonu üretir |
| `sim konvoy <n>` / `sim temizle` | Konvoy sayacını simüle eder veya tüm simülasyon durumlarını temizler |

---

## 3. OBU — Ambulans Yazılımı (`ambulance-nodemcu-code/`)

NodeMCU ESP8266 üzerinde çalışan OBU birimi, **güvenli arıza (fail-safe)** prensibiyle tasarlanmıştır; belirsizlik veya bağlantı sorunu oluştuğunda her zaman **KIRMIZI** durumuna düşer.

| Sistem Durumu | Yeşil LED (`D1`) | Kırmızı LED (`D2`) | Açıklama |
| :--- | :---: | :---: | :--- |
| **Açılış / Wi-Fi veya MQTT koptu** | Kapalı | **Yanıp söner** (`400 ms`) | Broker bağlantısı kurulana kadar fail-safe |
| **RSU `offline` (LWT) veya `10 sn` heartbeat yok** | Kapalı | **Sabit Yanar** | RSU elektrik/internet kesintisi veya donma |
| **Karar `allow: false` (yasak)** | Kapalı | **Sabit Yanar** | Ret nedeni Seri Monitör'e loglanır |
| **Bağlı + RSU çevrimiçi + taze karar + `allow: true`** | **Sabit Yanar** | Kapalı | Sollama güvenli |

* **Sahte Offline Koruması:** RSU kendi `.../status` kanalına abone olarak eski soket LWT'sinden düşen sahte `"offline"` mesajını anında `"online"` ile düzeltir; OBU da canlı artan `seq` heartbeat akışı aldığında kilitlenmeyi otomatik çözer (açılışta ölü RSU'nun eski retained kararıyla yanlış Yeşil yakmama kuralı korunur).

---

## 4. MQTT Kanalları ve Sözleşme Özeti

Her iki birim `gizli_ayarlar.h` içindeki `MQTT_TLS_KULLAN` sabitiyle **geliştirme (`broker.emqx.io:1883`, şifresiz)** ve **sunum (HiveMQ Cloud `8883`, TLS)** modlarını destekler (`keepalive = 20 sn`).

| Topic (`<ONEK>/...`) | Yön | Retained | Açıklama |
| :--- | :--- | :---: | :--- |
| `.../decision` | RSU → OBU & App | **Evet** | Karar ve 2 sn heartbeat (`allow`, `led`, `reasons`, `ttc_s`, `hasTtc`, `seq`) |
| `.../telemetry` | RSU → App | Hayır | Olay anında + 1,5 sn canlı telemetri (`mode`, `vA_*`, `vLead_cms`, `vB_cms`, `yB_cm`, `zoneCount`, `manualBlock`) |
| `.../stats` | RSU → App | **Evet** | Toplam geçişler, ambulans sayısı, ortalama hız ve ret nedeni dağılımı |
| `.../config` | RSU → App | **Evet** | Güncel ayarlar (`manualBlock`, `safetyFactor`, `maxZoneVehicles`) |
| `.../status` | RSU → OBU & App | **Evet** | Düz metin `"online"` / LWT `"offline"` |
| `.../cmd` | App → RSU | Hayır | Kısmi JSON komutları (`manualBlock`, `safetyFactor`, `maxZoneVehicles`, `resetCounter`, `resetStats`) |

---

## 5. Kurulum ve Yükleme Adımları (Arduino IDE)

### A. Kart Paketleri (Boards Manager)
1. **RSU için:** `esp32` *(Espressif Systems)* → Kart seçimi: **`DOIT ESP32 DEVKIT V1`**
2. **OBU için:** `esp8266` *(ESP8266 Community)* → Kart seçimi: **`NodeMCU 1.0 (ESP-12E Module)`**

### B. Gerekli Kütüphaneler (Library Manager)
Her iki birim için şu 2 kütüphane kurulmalıdır:
* **`PubSubClient`** *(Nick O'Leary)*
* **`ArduinoJson`** *(Benoit Blanchon — v7.x)*

### C. Bağlantı Ayarlarını Girme ve Yükleme
1. Hem [`rsu-esp32-code/gizli_ayarlar.h`](rsu-esp32-code/gizli_ayarlar.h) hem [`ambulance-nodemcu-code/gizli_ayarlar.h`](ambulance-nodemcu-code/gizli_ayarlar.h) dosyasını açıp aşağıdaki alanları **birebir aynı** değerlerle doldurun:
   ```cpp
   #define WIFI_SSID        "2.4GHz_AG_ADINIZ"
   #define WIFI_SIFRE       "WIFI_SIFRENIZ"
   #define MQTT_TOPIC_ONEK  "bsm313_akilli_sollama_2026/v2i/rsu01"
   ```
2. İki kartta da **2.4 GHz (WPA2-Personal)** Wi-Fi ağı kullandığınızdan emin olun.
3. Önce `rsu-esp32-code/rsu-esp32-code.ino` dosyasını ESP32'ye, ardından `ambulance-nodemcu-code/ambulance-nodemcu-code.ino` dosyasını NodeMCU'ya yükleyin ve `115200 baud` Seri Monitör üzerinden bağlantıyı doğrulayın.

> **Güvenlik Notu:** `gizli_ayarlar.h` dosyaları depoda boş şablon olarak tutulur. Kendi Wi-Fi şifrenizi ve HiveMQ kimlik bilgilerinizi girdikten sonra bu değişiklikleri GitHub'a commit etmeyin.
