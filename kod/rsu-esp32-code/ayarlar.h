#pragma once

#include <stdint.h>

// =============================================================================
// RSU (ESP32 DevKit V1 — 30 Pin) Sabitleri ve Varsayilan Ayarlar
// Referans: maket_kordinatlari_ve_pin_semasi.md & devre-semasi-1-rsu.svg
// =============================================================================

namespace Ayarlar {

// --- ESP32 Pin Haritasi (GPIO Numaralari) ---
constexpr uint8_t PIN_IR1_SAG_GIRIS     = 25;  // D25: Sag serit hiz kapisi giris t1 (Y = 20.0 cm)
constexpr uint8_t PIN_IR2_SAG_CIKIS     = 26;  // D26: Sag serit hiz kapisi cikis t2 / sayac +1 (Y = 30.0 cm)
constexpr uint8_t PIN_IR3_KONVOY_CIKIS  = 32;  // D32: Sag serit sollama bolgesi cikis / sayac -1 (Y = 85.0 cm)
constexpr uint8_t PIN_IR4_KARSI_CIKIS   = 14;  // D14: Karsi serit hiz kapisi cikis t2 (Y = 95.0 cm)
constexpr uint8_t PIN_IR5_KARSI_GIRIS   = 27;  // D27: Karsi serit hiz kapisi giris t1 (Y = 105.0 cm)
constexpr uint8_t PIN_HALL_AMBULANS     = 18;  // D18: HW-477 dijital Hall sensoru (Y = 17.0 cm)

// --- Maket Geometri ve 1:32 Olcek + 2.0x Zaman Olcegi Sabitleri ---
constexpr float MAKET_OLCEK_CARPANI     = 32.0f;   // 1:32 fiziksel uzunluk olcegi
constexpr float ZAMAN_OLCEK_CARPANI     = 2.0f;    // 90 km/h yol sinirina kalibre zaman olcegi
// 1 cm/s (maket) * 32 * 0.036 * 2.0 = 2.304 km/h (or: 20 cm/s -> 46 km/h, 39 cm/s -> 90 km/h)
constexpr float CMS_DEN_KMH_CARPANI     = MAKET_OLCEK_CARPANI * 0.036f * ZAMAN_OLCEK_CARPANI;

constexpr float KAPI_MESAFESI_CM         = 10.0f;   // IR-1 -> IR-2 ve IR-5 -> IR-4 arasi mesafe
constexpr float SAG_KAPI_CIKIS_Y_CM      = 30.0f;   // IR-2 konumu (sollama baslangic noktasi)
constexpr float KONVOY_CIKIS_Y_CM        = 85.0f;   // IR-3 konumu (sag serit konvoy cikis / sayac -1)
constexpr float KARSI_KAPI_CIKIS_Y_CM    = 95.0f;   // IR-4 konumu (karsi serit hiz cikisi ve Y_B baslangici)
constexpr float VIRAJ_BASLANGIC_Y_CM         = 105.0f;  // Yasak bolge / viraj siniri (Y_viraj)
constexpr float VIRAJ_IR3_MIN_AMBULANS_Y_CM  = 55.0f;   // IR-3'te ambulans sayilmasi icin tahmini min Y_A
constexpr float KARSI_SERIT_BOSALMA_Y_CM     = 15.0f;   // Karsi arac bu konumun altina inince serit bosalir

constexpr float AMBULANS_BOYU_CM         = 16.2f;   // Ambulans uzunlugu
constexpr float DIGER_ARAC_BOYU_CM       = 17.5f;   // Diger araclarin uzunlugu

// --- Hiz Sinirlari ve Fail-Safe Zaman Asimlari ---
constexpr float    MIN_GECERLI_HIZ_CMS          = 5.0f;    // En dusuk gecerli maket hizi (cm/s)
constexpr float    MAKS_GECERLI_HIZ_CMS         = 200.0f;  // En yuksek gecerli maket hizi (cm/s)
constexpr float    VARSAYILAN_KARSI_HIZ_CMS     = 40.0f;   // IR-5 atlanip dogrudan IR-4 tetiklenirse guvenli hiz

constexpr uint32_t KAPI_ZAMAN_ASIMI_MS          = 3000UL;   // Hiz kapisi 3 sn icinde bitmezse iptal et
constexpr uint32_t HALL_BEKLEME_ZAMAN_ASIMI_MS  = 5000UL;   // Hall sonrasi 5 sn icinde IR-1 gelmezse iptal et
constexpr uint32_t AMBULANS_AKTIF_SURE_MS       = 12000UL;  // Ambulans gercek hizinin aktif kalma suresi
constexpr uint32_t KARSI_ARAC_MAKS_TAKIP_MS     = 12000UL;  // Karsi arac icin ust takip suresi (oto serbest birakma)
constexpr uint32_t VIRAJ_YASAK_SURESI_MS        = 4500UL;   // Ambulans viraja girince KIRMIZI kalma suresi (4.5 sn)

// --- IR ve Hall Cift Tetikleme (Govde Boslugu) Korumasi ---
// El ile itilen oyuncak araclarda tekerlek/cam bosluklarindan cift sayim olmasini onler:
// Sensorun yeni araci kabul etmesi icin hem kilit suresi dolmali hem de kesintisiz BOS (HIGH) kalmalidir.
constexpr uint32_t IR_KILIT_SURESI_MS           = 250UL;
constexpr uint32_t IR_BOS_KALMA_SURESI_MS       = 80UL;
constexpr uint32_t HALL_KILIT_SURESI_MS         = 500UL;
constexpr uint32_t HALL_BOS_KALMA_SURESI_MS     = 80UL;

// --- Varsayilan Sollama Karar Motoru Parametreleri (Calisirken Degistirilebilir) ---
constexpr float    VARSAYILAN_NOMINAL_AMBULANS_HIZI_CMS   = 30.0f;  // Bekleme modunda tahmini ambulans hizi (~69 km/h)
constexpr float    VARSAYILAN_GUVENLIK_KATSAYISI          = 1.10f;  // TTC guvenlik carpani (k)
constexpr uint8_t  VARSAYILAN_MAKS_KONVOY_ARAC            = 3;      // Bolgede >= 3 arac varsa KONVOY_DOLU
constexpr float    VARSAYILAN_MIN_HIZ_FARKI_CMS           = 2.0f;   // Ambulansin ondeki aractan en az hiz fazlasi
constexpr float    VARSAYILAN_GORECELI_SOLLAMA_MESAFESI_CM = 18.0f; // Hareketli arac sollamasi icin goreceli mesafe
constexpr float    VARSAYILAN_SABIT_MANEVRA_MESAFESI_CM   = 22.0f;  // Bos / sabit senaryo icin manevra mesafesi

// --- Seri Monitor, MQTT ve NVS Kalici Kayit Sabitleri ---
constexpr uint32_t SERI_PORT_HIZI               = 115200UL;
constexpr uint32_t DURUM_YAZDIRMA_ARALIGI_MS    = 2000UL;  // Yalnizca 'oto ac' secilirse kullanilir
constexpr uint32_t ISTATISTIK_KAYIT_ARALIGI_MS  = 15000UL; // ESP32 flash omru icin seyrek kayit

constexpr uint32_t MQTT_HEARTBEAT_ARALIGI_MS    = 2000UL;  // NodeMCU fail-safe icin periyodik decision yayini
constexpr uint32_t MQTT_TELEMETRI_ARALIGI_MS    = 1500UL;  // Uygulamaya periyodik telemetri yayini
constexpr uint32_t MQTT_YENIDEN_BAGLANMA_MS     = 5000UL;  // Non-blocking yeniden baglanma araligi
constexpr uint16_t MQTT_KEEPALIVE_SN            = 20U;     // Hotspot/public broker dalgalanmalarina dayanikli keepalive
constexpr uint16_t MQTT_TAMPON_BOYUTU           = 768U;    // stats + telemetry JSON'lari icin genis tampon

}  // namespace Ayarlar
