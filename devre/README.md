# Elektronik Devre Şemaları ve Gerçek Donanım Kurulumu

Bu klasör, **Altyapı Destekli Akıllı Sollama Sistemi (V2I)** projesinin yol kenarı birimi (**RSU — ESP32**) ve ambulans içi birimi (**OBU — NodeMCU ESP8266**) için elektronik devre şemalarını (`.png` / `.svg`) ve fiziksel prototip üzerindeki gerçek kurulum fotoğraflarını içerir.

Ayrıntılı donanım tasarımı ve pist yerleşimi için ilgili rapor bölümüne bakabilirsiniz: [03_Donanim_Tasarimi_ve_Devre_Semalari.pdf](../docs/03_Donanim_Tasarimi_ve_Devre_Semalari.pdf) · [Ana README](../README.md)

---

## 1. RSU — Yol Kenarı Birimi (ESP32 DevKit V1, 30 Pin)

RSU birimi **5V 2A sabit USB Type-C** kaynağı ile beslenir. Tüm kızılötesi engel sensörleri (**5 × HW-201**) ve manyetik kimlik sensörü (**HW-477 Hall-Effect**) ESP32'nin **3,3V güç rayı** üzerinden çalıştırılır. Wi-Fi iletimi sırasındaki ani akım piklerinin işlemciyi sıfırlamasını önlemek amacıyla breadboard güç rayına **470 µF 16V** elektrolitik kondansatör bağlanmıştır.

| Elektronik Devre Şeması | Gerçek Donanım Kurulumu (Maket İçi) |
| :---: | :---: |
| <img src="devre-semasi1-rsu.png" alt="RSU (ESP32 DevKit V1) elektronik devre şeması" height="440"> | <img src="rsu-fotograf.jpeg" alt="RSU gerçek breadboard ve ESP32 kurulum fotoğrafı" height="440"> |
| [Tam çözünürlüklü PNG](devre-semasi1-rsu.png) · [Vektörel SVG](devre-semasi1-rsu.svg) | [Orijinal Fotoğraf](rsu-fotograf.jpeg) |

### RSU Pin ve Pist Koordinat Haritası

Maket pist **50,0 cm × 140,0 cm** ölçülerindedir (`1:32` fiziksel ölçek; sağ şerit `+Y` gidiş, sol şerit `−Y` karşı geliş, `Y = 105,0 cm` sonrası viraj ve sollama yasağı bölgesidir).

| Bileşen | Maket Konumu `(X, Y)` cm | ESP32 Pini / GPIO | Besleme | Görev ve Sinyal Tipi |
| :--- | :---: | :---: | :---: | :--- |
| **HW-477 (Hall-Effect)** | `(37,5 ; 17,0)` | `D18` / `GPIO18` | `3,3V` | Ambulans kimlik tespiti (`FALLING ISR`, `3,3V`) |
| **HW-201 #1 (IR-1)** | `(44,5 ; 20,0)` | `D25` / `GPIO25` | `3,3V` | Sağ şerit hız kapısı giriş `t1` (`FALLING ISR`, `3,3V`) |
| **HW-201 #2 (IR-2)** | `(44,5 ; 30,0)` | `D26` / `GPIO26` | `3,3V` | Sağ şerit çıkış `t2` (`d = 10 cm`) ve konvoy sayacı `+1` |
| **HW-201 #3 (IR-3)** | `(44,5 ; 85,0)` | `D32` / `GPIO32` | `3,3V` | Konvoy bölge çıkışı ve sayaç `−1` *(optik siperlikli)* |
| **HW-201 #4 (IR-4)** | `(19,0 ; 95,0)` | `D14` / `GPIO14` | `3,3V` | Karşı şerit hız kapısı çıkış `t2` *(optik siperlikli)* |
| **HW-201 #5 (IR-5)** | `(19,0 ; 105,0)` | `D27` / `GPIO27` | `3,3V` | Karşı şerit giriş `t1` *(viraj başı, anında fail-safe)* |
| **470 µF 16V Kondansatör** | Breadboard güç rayı | `3,3V` / `GND` | `3,3V` | Wi-Fi akım piklerine karşı gerilim kararlılığı |

---

## 2. OBU — Ambulans Birimi (NodeMCU ESP8266)

OBU birimi kablosuz taşınabilirlik için **18650 (3,7V) Li-ion pil → TP4056 Type-C BMS → Güç Anahtarı → MT3608 (5,0V yükseltici) → 470 µF 16V kondansatör → NodeMCU** güç zinciri ile beslenir. RSU'dan MQTT üzerinden aldığı sollama kararını sürücü kabinindeki **Yeşil** ve **Kırmızı** 5 mm LED'ler aracılığıyla (her biri `220 Ω` seri dirençle) anlık olarak yansıtır.

| Elektronik Devre Şeması | Gerçek Donanım Kurulumu (Ambulans İçi) |
| :---: | :---: |
| <img src="devre-semasi2-obu.png" alt="OBU (NodeMCU ESP8266) elektronik devre şeması" height="440"> | <img src="obu-fotograf.jpeg" alt="OBU gerçek ambulans içi devre kurulum fotoğrafı" height="440"> |
| [Tam çözünürlüklü PNG](devre-semasi2-obu.png) · [Vektörel SVG](devre-semasi2-obu.svg) | [Orijinal Fotoğraf](obu-fotograf.jpeg) |

### OBU Pin ve Güç Bağlantı Haritası

| Bileşen | Konum | NodeMCU Pini / GPIO | Görev ve Durum |
| :--- | :---: | :---: | :--- |
| **Yeşil 5 mm LED + 220 Ω** | Ambulans kabin | `D1` / `GPIO5` | Sollama güvenli göstergesi (`YESIL`) |
| **Kırmızı 5 mm LED + 220 Ω** | Ambulans kabin | `D2` / `GPIO4` | Tehlike / Yasak / Bağlantı koptu fail-safe (`KIRMIZI`) |
| **Güç Zinciri + 470 µF 16V** | Ambulans şasi içi | `VIN (5V)` / `GND` | `18650 (3,7V)` → `TP4056` → Anahtar → `MT3608 (5,0V)` |
| **Neodyum Mıknatıs** | Ön tampon altı | — | `Y = 17,0 cm`'deki Hall sensörünü tetikleyerek kimlik doğrulama |

---

## 3. Kurulum ve Saha Notları

* **IR-3 / IR-4 Optik Crosstalk Önlemi:** İlk kurulumda `Y = 95,0 cm` hizasında tam karşı karşıya kalan `IR-3` ve `IR-4` sensörleri arasında optik etkileşim (crosstalk) gözlendiği için `IR-3` sensörü **`Y = 85,0 cm`** konumuna alınmış ve her iki sensöre siyah optik siperlik eklenmiştir.
* **Mıknatıs ve Tetikleme Sırası:** Neodyum mıknatıs ambulansın ön tamponu altında yer aldığından sağ şerit geçiş sırası kesin olarak **`Hall (17 cm) → IR-1 (20 cm) → IR-2 (30 cm)`** biçimindedir.
* **Gerilim Kararlılığı:** Her iki birimde Wi-Fi iletimi sırasındaki anlık akım çekimlerinde brownout/reset yaşanmaması için **470 µF 16V** filtre kondansatörü güç hattına paralel bağlı olmalıdır.
* **MT3608 Çıkış Ayarı:** OBU devresini NodeMCU'ya bağlamadan önce MT3608 yükseltici modülünün çıkış geriliminin multimetre ile tam **`5,0V`** seviyesine ayarlandığından emin olun.

---

## 4. Klasör İçeriği

| Dosya | Açıklama |
| :--- | :--- |
| [`devre-semasi1-rsu.png`](devre-semasi1-rsu.png) | RSU (ESP32 DevKit V1) elektronik devre şeması (PNG) |
| [`devre-semasi1-rsu.svg`](devre-semasi1-rsu.svg) | RSU (ESP32 DevKit V1) vektörel devre şeması (SVG) |
| [`rsu-fotograf.jpeg`](rsu-fotograf.jpeg) | RSU gerçek donanım kurulum fotoğrafı |
| [`devre-semasi2-obu.png`](devre-semasi2-obu.png) | OBU (NodeMCU ESP8266 + güç katmanı) elektronik devre şeması (PNG) |
| [`devre-semasi2-obu.svg`](devre-semasi2-obu.svg) | OBU (NodeMCU ESP8266 + güç katmanı) vektörel devre şeması (SVG) |
| [`obu-fotograf.jpeg`](obu-fotograf.jpeg) | OBU gerçek ambulans içi kurulum fotoğrafı |
