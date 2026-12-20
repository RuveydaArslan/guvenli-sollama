# Altyapı Destekli Akıllı Sollama Sistemi (V2I)

**Ambulans öncelikli, Nesnelerin İnterneti tabanlı sollama karar, izleme ve yönetim sistemi**

| | |
|---|---|
| **Ders** | BSM 313 – Nesnelerin İnterneti ve Uygulamaları |
| **Kurum** | Sakarya Üniversitesi, Bilgisayar ve Bilişim Bilimleri Fakültesi, Bilgisayar Mühendisliği Bölümü |
| **Ekip Üyesi 1** | Ahmet Faruk İkiz| 
| **Ekip Üyesi 2** | Rümeysa Ceran |
| **Ekip Üyesi 3** | Rüveyda Arslan |
| **Dönem** | 2026 |

<p align="center">
  <img src="docs/gorseller/maket_pist_rsu.jpeg" alt="Çalışan fiziksel maket ve RSU sensör yerleşimi" height="420">
  &nbsp;
  <img src="docs/gorseller/maket_ambulans_obu.jpeg" alt="Ambulans üzerindeki OBU birimi yeşil LED ile sollama izni veriyor" height="420">
</p>

---

## İçindekiler

- [Proje hakkında](#proje-hakkında)
- [Nasıl çalışır?](#nasıl-çalışır)
- [Kullanılan teknolojiler](#kullanılan-teknolojiler)
- [Maket](#maket)
- [Mobil uygulama](#mobil-uygulama)
- [Karar motoru](#karar-motoru)
- [MQTT haberleşmesi](#mqtt-haberleşmesi)
- [Devre şemaları](#devre-şemaları)
- [Tasarım diyagramları](#tasarım-diyagramları)
- [Test senaryoları](#test-senaryoları)
- [Maliyet](#maliyet)
- [İş modeli ve büyük veri](#iş-modeli-ve-büyük-veri)
- [Depo yapısı](#depo-yapısı)
- [Kurulum ve çalıştırma](#kurulum-ve-çalıştırma)
- [Proje raporu](#proje-raporu)

---

## Proje hakkında

İki şeritli, bölünmemiş ve çift yönlü yollarda öndeki yavaş aracı sollamak isteyen sürücü, karşıdan gelen aracın uzaklığını ve hızını özellikle viraj, tepe ve gece gibi görüşün kısıtlı olduğu koşullarda doğru kestiremez. Hatalı bir sollama kararı kafa kafaya çarpışmaya yol açabilir. Ambulans sürücüleri bu riski diğer sürücülerden çok daha sık üstlenir; kalp krizi, inme ve ağır travma vakalarında her dakika hastanın yaşam şansını doğrudan etkiler.

Bu projede yol kenarına yerleştirilen sensörlerle öndeki aracın hızı, karşı şeritteki araç ve virajın yakınlığı ölçülür. Güvenli sollama kararı milisaniyeler içinde hesaplanır ve ambulans sürücüsüne basit bir **Yeşil / Kırmızı** gösterge ve sesli uyarı ile iletilir. Sistem 1:32 ölçekli fiziksel bir maket üzerinde uçtan uca gerçeklenmiştir.

**Öne çıkan özellikler**

- **Uçta karar (Edge Computing):** Hız ölçümü, kimlik eşleştirme ve kinematik / çarpışma süresi (TTC) hesapları yol kenarı biriminde (RSU) yapılır; karar internet gecikmesine bağlı değildir.
- **Dört katmanlı güvenlik kontrolü:** Acil durum yasağı, bölge doluluğu, hız farkı ve viraj sınırı, karşı şerit ve çarpışma süresi aynı anda değerlendirilir; reddedilen kararda bütün ret nedenleri bildirilir.
- **Güvenli arıza (fail-safe):** Bağlantı koptuğunda, RSU kapandığında ya da donduğunda ambulanstaki birim (OBU) her zaman **KIRMIZI**'ya geçer.
- **İnternet üzerinden yönetim:** Mobil uygulama ile canlı izleme, acil sollama yasağı, güvenlik katsayısı ve konvoy limiti ayarı, sayaç sıfırlama ve sesli "Sollayabilirsin" uyarısı.
- **Bulutta karar geçmişi:** Karar değişiklikleri zaman damgası ve ret nedeniyle Google Firebase Realtime Database'e kaydedilir.

---

## Nasıl çalışır?

![Genel sistem mimarisi](docs/gorseller/sistem_mimarisi.png)

1. Ambulansın ön tamponu altındaki mıknatıs, yol kenarındaki **Hall-Effect** sensörden geçerken ambulans tanınır.
2. Ambulans **IR-1** ve **IR-2** kızılötesi hız kapılarından geçer; iki sensör arasındaki süreden gerçek hızı ölçülür. Öndeki aracın hızı da aynı kapılarla ölçülür.
3. Karşı şeritten gelen araç **IR-5** (viraj başı) ve **IR-4** sensörlerinden geçer; hızı ve anlık konumu hesaplanır.
4. **RSU (ESP32)** dört katmanlı karar motorunu çalıştırır ve kararı MQTT ile yayınlar.
5. **OBU (NodeMCU)** kararı alıp ambulans kabinindeki yeşil ya da kırmızı LED'i yakar; mobil uygulama kararı, hızları ve ret nedenlerini gösterir.

---

## Kullanılan teknolojiler

### Donanım

| Birim | Bileşen | Görev |
|---|---|---|
| **RSU** (yol kenarı birimi) | ESP32 DevKit V1 (30 pin) | Sensör okuma, karar motoru, MQTT yayını |
| | 5 × HW-201 (FC-51) kızılötesi engel sensörü | Sağ ve karşı şerit hız kapıları, konvoy sayacı |
| | HW-477 Hall-Effect sensörü | Ambulans kimlik tespiti |
| | 470 µF 16V kondansatör, 5V 2A USB besleme | Wi-Fi akım piklerine karşı kararlı besleme |
| **OBU** (ambulans birimi) | NodeMCU ESP8266 (CP2102) | Kararı alma ve LED sürme |
| | Yeşil ve kırmızı 5 mm LED, 220 Ω direnç | "Sollama güvenli" / "Tehlike" göstergesi |
| | 18650 Li-ion pil, TP4056 şarj modülü, MT3608 5V yükseltici | Taşınabilir güç katmanı |
| | Neodyum mıknatıs | Hall sensörü ile ambulansın tanınması |

### Yazılım ve platformlar

| Alan | Teknoloji |
|---|---|
| Gömülü yazılım | Arduino IDE, C/C++; modüler ve bloklamasız (non-blocking) yapı, kesme (interrupt) tabanlı hız ölçümü |
| Haberleşme | MQTT (broker.emqx.io:1883); LWT, retained mesajlar, 2 sn heartbeat |
| Veri biçimi | JSON |
| Mobil uygulama | MIT App Inventor 2, UrsPahoMqttClient eklentisi, sesli uyarı |
| Bulut veri saklama | Google Firebase Realtime Database |
| Önerilen saha mimarisi | Apache Kafka, Apache Flink, Apache Spark, Redis, TimescaleDB/PostGIS, MinIO/Iceberg, Grafana, Kubernetes |

---

## Maket

Prototip, 50 cm × 140 cm ölçülerinde, katlanabilir, çift şeritli bir maket pist üzerine kurulmuştur (1:32 fiziksel ölçek, 3× masaüstü demo zaman ölçeği). Sağ şerit gidiş, sol şerit karşı geliş yönüdür; Y = 105 cm sonrası viraj ve sollama yasağı bölgesidir. Testlerde 1 ambulans ve 2 binek olmak üzere 3 oyuncak araç kullanılmıştır.

| Pist ve RSU sensör yerleşimi | Ambulans ve OBU (yeşil LED yanıyor) |
|---|---|
| ![Maket pist ve sensörler](docs/gorseller/maket_pist_rsu.jpeg) | ![Ambulans ve OBU](docs/gorseller/maket_ambulans_obu.jpeg) |

**Sensör yerleşimi**

| Sensör | Konum (X, Y) cm | ESP32 pini | Görevi |
|---|---|---|---|
| Hall (HW-477) | (37,5 ; 17,0) | GPIO18 | Ambulans kimlik tespiti |
| IR-1 | (44,5 ; 20,0) | GPIO25 | Sağ şerit hız kapısı girişi |
| IR-2 | (44,5 ; 30,0) | GPIO26 | Sağ şerit hız kapısı çıkışı, konvoy sayacı +1 |
| IR-3 | (44,5 ; 85,0) | GPIO32 | Konvoy bölgesi çıkışı, sayaç −1 |
| IR-4 | (19,0 ; 95,0) | GPIO14 | Karşı şerit hız kapısı çıkışı |
| IR-5 | (19,0 ; 105,0) | GPIO27 | Karşı şerit girişi (viraj başı, anında fail-safe) |

IR-3 ve IR-4 sensörleri arasında gözlenen optik etkileşim nedeniyle IR-3, 85 cm konumuna alınmış ve iki sensöre siyah optik siperlik eklenmiştir.

---

## Mobil uygulama

MIT App Inventor 2 ile geliştirilen uygulama, MQTT kanallarına abone olarak canlı hız, çarpışma süresi, araç sayacı, ret nedeni ve istatistikleri gösterir. Uygulamadan acil sollama yasağı açılabilir, güvenlik katsayısı ve konvoy limiti değiştirilebilir, sayaçlar sıfırlanabilir. Sollama izni yeşile döndüğünde sürücüye sesli olarak "Sollayabilirsin" denir.

| Sollama uygun | Sollama yok (bölge dolu) |
|---|---|
| <img src="docs/gorseller/mobil_uygulama_sollama_uygun.jpeg" alt="Mobil uygulama: sollama uygun" width="300"> | <img src="docs/gorseller/mobil_uygulama_sollama_yok.jpeg" alt="Mobil uygulama: sollama yok" width="300"> |

**Karar geçmişi:** MQTT anlık durumu taşır ama geçmişi saklamaz. Bu yüzden uygulama, karar ya da ret nedeni her değiştiğinde "tarih-saat · UYGUN/YOK · neden" biçiminde bir kaydı Firebase Realtime Database'e yazar (örneğin `18.12 14:52:07 · YOK · Sollama bölgesi dolu`). En fazla son 100 kayıt saklanır, ekranda en yeni 10 karar gösterilir.

---

## Karar motoru

Sistem bekleme modunda nominal hızla yolu canlı izler (`CANLI_BEKLEME`). Ambulans Hall → IR-1 → IR-2 kapısından geçtiğinde ölçülen gerçek hızı 12 saniye boyunca devreye girer (`AKTIF_AMBULANS`). Karar, dört güvenlik kontrolünün hepsi erken çıkış yapılmadan değerlendirilerek üretilir:

| Katman | Kontrol | Ret kodu |
|---|---|---|
| 1 | Mobil uygulamadan acil durum yasağı açık mı? | `MANUEL_ACIL_YASAK` |
| 2 | Sollama bölgesindeki araç sayısı limite ulaştı mı? (varsayılan 3) | `KONVOY_DOLU` |
| 3 | Öndeki araçla hız farkı yeterli mi, sollama viraj sınırından önce bitiyor mu? | `HIZ_FARKI_YETERSIZ`, `VIRAJ_MESAFESI_YETERSIZ` |
| 4 | Karşı şeritten araç geliyor mu, çarpışma süresi yeterli mi? | `KARSI_ARAC_YAKLASIYOR`, `KARSI_ARAC_TEHLIKESI` |

**Kullanılan bağıntılar**

```text
Karşı araç hızı ve konumu :  v_B = 10,0 / Δt(5→4)          Y_B(t) = 95,0 − v_B · (t − t_B4)
Sollama süresi ve bitişi  :  t_sollama = d_rel / (v_A − v_ön)   (d_rel = 18 cm)
                             Y_bitiş = Y_A + v_A · t_sollama ≤ 105,0 cm
Çarpışma süresi (TTC)     :  TTC = (Y_B(t) − Y_A) / (v_A + v_B) ≥ k_güvenlik · t_sollama   (k = 1,10)
```

**Güvenli arıza:** OBU açılışta ve Wi-Fi ya da MQTT bağlantısı koptuğunda kırmızı LED'i yakıp söndürür. RSU'nun kapanması MQTT LWT ("offline") mesajıyla, donması ise 2 saniyelik heartbeat akışının kesilmesiyle anlaşılır.

Sensörlerde oyuncak araçların gövde boşluklarından kaynaklanan çift sayımı önlemek için her kızılötesi kanalda 80 ms kesintisiz sinyal şartı ve 250 ms kilitleme filtresi uygulanır.

---

## MQTT haberleşmesi

Birimler halka açık MQTT sunucusu `broker.emqx.io:1883` üzerinden, `bsm313_akilli_sollama_2026/v2i/rsu01` öneki altındaki altı konuyla haberleşir:

| Konu | Yön | Retained | İçerik |
|---|---|---|---|
| `.../decision` | RSU → OBU ve uygulama | Evet | Karar ve 2 sn heartbeat (izin, LED, ret nedenleri, TTC, sıra no) |
| `.../telemetry` | RSU → uygulama | Hayır | Mod, hızlar, karşı araç konumu, bölge araç sayısı |
| `.../stats` | RSU → uygulama | Evet | Toplam geçiş, ambulans sayısı, izin ve ret dağılımı |
| `.../config` | RSU → uygulama | Evet | Güncel ayarlar (uygulama açılışında eşitleme) |
| `.../status` | RSU → OBU ve uygulama | Evet | "online" / LWT ile "offline" |
| `.../cmd` | Uygulama → RSU | Hayır | Acil yasak, sayaç sıfırlama, güvenlik katsayısı, konvoy limiti |

---

## Devre şemaları

| RSU (ESP32 DevKit V1) | OBU (NodeMCU ESP8266 ve güç katmanı) |
|---|---|
| ![RSU devre şeması](docs/gorseller/rsu_devre_semasi.png) | ![OBU devre şeması](docs/gorseller/obu_devre_semasi.png) |

RSU, 5V 2A USB Type-C ile beslenir ve bütün sensörleri 3,3V hattından okur. OBU, taşınabilirlik için 18650 pil → TP4056 şarj modülü → güç anahtarı → MT3608 (5V) → 470 µF kondansatör → NodeMCU zinciriyle beslenir.

---

## Tasarım diyagramları

| Kullanım durumu | Sıra (sequence) |
|---|---|
| ![Kullanım durumu diyagramı](docs/gorseller/kullanim_durumu_diyagrami.png) | ![Sıra diyagramı](docs/gorseller/sira_diyagrami.png) |

| Etkinlik (karar motoru) | Durum makineleri |
|---|---|
| ![Etkinlik diyagramı](docs/gorseller/etkinlik_diyagrami.png) | ![Durum diyagramları](docs/gorseller/durum_diyagramlari.png) |

---

## Test senaryoları

Sistem beş senaryoda uçtan uca test edilmiştir. Her senaryoda RSU seri monitör çıktısı, OBU LED tepkisi ve mobil uygulamadaki görsel ve sesli bildirim birlikte kontrol edilmiştir.

| No | Senaryo | Beklenen karar | Durum |
|---|---|---|---|
| 1 | Boş yol ve uygun hız | YEŞİL ve sesli "Sollayabilirsin" | Başarılı |
| 2 | Önde yavaş araç ve ambulans, karşı şerit boş | Hız ve viraj uygunsa YEŞİL, değilse KIRMIZI | Başarılı |
| 3 | Karşı şeritten araç gelişi (IR-5 → IR-4) | `KARSI_ARAC_TEHLIKESI` ile KIRMIZI, geçişten sonra YEŞİL | Başarılı |
| 4 | Sağ şeritte 3 araç (bölge dolu) | `KONVOY_DOLU` ile KIRMIZI, IR-3 sonrası YEŞİL | Başarılı |
| 5 | Mobil acil yasak ve RSU bağlantı kesintisi | Anında KIRMIZI (acil yasak / fail-safe) | Başarılı |

---

## Maliyet

| Bölüm | Tutar | Oran |
|---|---|---|
| Maket (pist, oyuncak araçlar, malzemeler) | 1.370,00 TL | %44,1 |
| RSU (ESP32, sensörler, besleme) | 863,00 TL | %27,8 |
| OBU (NodeMCU, pil ve güç katmanı, LED'ler) | 875,00 TL | %28,1 |
| **Toplam** | **3.108,00 TL** | **%100** |

Ayrıntılı malzeme listesi için: [06_Maliyet_Analizi.pdf](docs/06_Maliyet_Analizi.pdf)

---

## İş modeli ve büyük veri

Sistem, mevcut ambulans filolarına sonradan takılabilen düşük maliyetli bir "Güvenli Sollama Destek Sistemi" ve bulut izleme hizmeti olarak ticarileştirilebilir. Hedef kitle 112 Acil Sağlık ekipleri, özel ambulans şirketleri, Sağlık Bakanlığı, Karayolları Genel Müdürlüğü ve belediyelerdir.

![İş modeli kanvası](docs/gorseller/is_modeli_kanvasi.png)

Tek bir RSU günde yaklaşık 112.800 mesaj üretir. 5.000 RSU'luk ulusal ölçekte bu, yılda yaklaşık 50,8 TB ham veri demektir. Güvenlik kritik karar her zaman uçta verilir; büyük veri katmanı kayıt, izleme ve analiz için önerilen yedi katmanlı Kappa mimarisiyle çalışır. Sistem kamera görüntüsü, plaka ya da sürücü kimliği toplamaz; yalnızca anonim hız ve şerit geçiş olaylarını işler (6698 sayılı KVKK).

| Ölçeklere göre yıllık veri hacmi | Önerilen Kappa mimarisi |
|---|---|
| ![Veri hacmi](docs/gorseller/veri_hacmi_olcekleri.png) | ![Kappa mimarisi](docs/gorseller/kappa_mimarisi.png) |

---

## Depo yapısı

```text
.
├── devre/        Elektronik devre şemaları
├── docs/         Proje raporunun bölümleri (PDF) ve README görselleri
│   └── gorseller/
├── kod/          RSU (ESP32) ve OBU (NodeMCU) gömülü yazılımları, mobil uygulama
├── maket/        Maket fotoğrafları
├── .gitignore
└── README.md
```

---

## Kurulum ve çalıştırma

1. **Arduino IDE**'ye ESP32 ve ESP8266 kart paketlerini ekleyin (Araçlar → Kart → Kart Yöneticisi).
2. `kod/` klasöründeki RSU yazılımını **ESP32 DevKit V1**'e, OBU yazılımını **NodeMCU ESP8266**'ya yükleyin. Yüklemeden önce kod içindeki Wi-Fi adı ve şifresini kendi ağınıza göre düzenleyin; kodun kullandığı kütüphaneleri Kütüphane Yöneticisi'nden kurun.
3. Sensörleri ve LED'leri [devre şemalarındaki](#devre-şemaları) pinlere bağlayın. Her iki birimde 470 µF kondansatörü unutmayın.
4. Mobil uygulama projesini (.aia) MIT App Inventor 2'ye aktarıp telefona kurun. Uygulama `broker.emqx.io:1883` sunucusuna otomatik bağlanır.
5. RSU açıldığında `.../status` konusuna "online" yayınlar; OBU bağlantı kurana kadar kırmızı LED'i yakıp söndürür, bağlantıdan sonra karara göre yeşil ya da kırmızı yanar.

---

## Proje raporu

Proje raporunun her bölümü, kendi kaynakçasıyla birlikte ayrı bir PDF olarak `docs` klasöründedir:

| Bölüm | Dosya |
|---|---|
| 1. Özet ve Proje Tanımı | [01_Ozet_ve_Proje_Tanimi.pdf](docs/01_Ozet_ve_Proje_Tanimi.pdf) |
| 2. Sistem Mimarisi ve Tasarım Süreci (UML Diyagramları) | [02_Sistem_Mimarisi_ve_UML_Diyagramlari.pdf](docs/02_Sistem_Mimarisi_ve_UML_Diyagramlari.pdf) |
| 3. Donanım Tasarımı, Pist Yerleşimi ve Elektronik Devre Şemaları | [03_Donanim_Tasarimi_ve_Devre_Semalari.pdf](docs/03_Donanim_Tasarimi_ve_Devre_Semalari.pdf) |
| 4. Yazılım Gerçeklemesi, Karar Motoru ve IoT Haberleşmesi | [04_Yazilim_Karar_Motoru_ve_IoT_Haberlesmesi.pdf](docs/04_Yazilim_Karar_Motoru_ve_IoT_Haberlesmesi.pdf) |
| 5. Test Senaryoları ve Deneysel Sonuçlar | [05_Test_Senaryolari_ve_Deneysel_Sonuclar.pdf](docs/05_Test_Senaryolari_ve_Deneysel_Sonuclar.pdf) |
| 6. Maliyet Analizi | [06_Maliyet_Analizi.pdf](docs/06_Maliyet_Analizi.pdf) |
| 7. İş Fikri ve İş Modeli Kanvası | [07_Is_Fikri_ve_Is_Modeli_Kanvasi.pdf](docs/07_Is_Fikri_ve_Is_Modeli_Kanvasi.pdf) |
| 8. Büyük Veri Analizi ve Ölçeklenebilir Altyapı | [08_Buyuk_Veri_Analizi_ve_Olceklenebilir_Altyapi.pdf](docs/08_Buyuk_Veri_Analizi_ve_Olceklenebilir_Altyapi.pdf) |
| 9. Sonuç ve Gelecek Çalışmalar | [09_Sonuc_ve_Gelecek_Calismalar.pdf](docs/09_Sonuc_ve_Gelecek_Calismalar.pdf) |
