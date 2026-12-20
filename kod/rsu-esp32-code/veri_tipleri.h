#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ayarlar.h"

// =============================================================================
// Ortak Veri Yapilari, Durum Tanimlari ve Ret Nedeni Bitleri
// =============================================================================

// Sollama yasagi nedenleri (bitmask): Ayni anda birden fazla neden aktif olabilir
enum RetNedeniBitleri : uint16_t {
  NEDEN_YOK                     = 0,
  NEDEN_MANUEL_ACIL_YASAK       = (1U << 0),  // Mobil / Seri acil durum yasagi acik
  NEDEN_KONVOY_DOLU             = (1U << 1),  // Sollama bolgesinde cok fazla arac var
  NEDEN_KARSI_ARAC_YAKLASIYOR   = (1U << 2),  // Karsi arac IR-5 -> IR-4 kapisinda (fail-safe)
  NEDEN_KARSI_ARAC_TEHLIKESI    = (1U << 3),  // Karsi arac ile TTC guvenli sinirin altinda
  NEDEN_HIZ_FARKI_YETERSIZ      = (1U << 4),  // Ambulans ondeki aractan yeterince hizli degil
  NEDEN_VIRAJ_MESAFESI_YETERSIZ = (1U << 5),  // Sollama viraja (105 cm) yetismiyor veya viraj yasak bolgesinde
};

// Karsi seritteki (sol serit) trafik durumu
enum class KarsiSeritDurumu : uint8_t {
  BOS     = 0,  // Karsi seritte tehdit olusturan arac yok
  KAPIDA  = 1,  // IR-5 tetiklendi, IR-4 bekleniyor (hiz henuz olculmedi)
  TAKIPTE = 2,  // IR-4 gecildi, sabit hizla canli konum Y_B(t) takip ediliyor
};

// RSU karar motorunun calisma modu
enum class CalismaModu : uint8_t {
  CANLI_BEKLEME  = 0,  // Ambulans kapidan gecmeden once canli yol takibi (nominal hizla)
  AKTIF_AMBULANS = 1,  // Ambulans Hall + IR-1 + IR-2'den gecti (gercek olculen hiz aktif)
};

// Calisma aninda Seri Monitor'den ve MQTT'den degistirilebilen parametreler
struct SistemAyarlari {
  bool    manuelYasakAktif          = false;
  float   guvenlikKatsayisi         = Ayarlar::VARSAYILAN_GUVENLIK_KATSAYISI;
  uint8_t maksKonvoyArac            = Ayarlar::VARSAYILAN_MAKS_KONVOY_ARAC;
  float   nominalAmbulansHiziCms    = Ayarlar::VARSAYILAN_NOMINAL_AMBULANS_HIZI_CMS;
  float   minHizFarkiCms            = Ayarlar::VARSAYILAN_MIN_HIZ_FARKI_CMS;
  float   goreceliSollamaMesafesiCm = Ayarlar::VARSAYILAN_GORECELI_SOLLAMA_MESAFESI_CM;
  float   sabitManevraMesafesiCm    = Ayarlar::VARSAYILAN_SABIT_MANEVRA_MESAFESI_CM;
};

// Sensor kapilarindan derlenen anlik yol ozeti (karar motorunun girdisi)
struct YolDurumu {
  CalismaModu      mod                  = CalismaModu::CANLI_BEKLEME;
  bool             ambulansHiziOlculdu  = false;
  float            ambulansHiziCms      = 0.0f;
  float            ambulansKonumYCm     = 0.0f;
  bool             virajYasakBolgesinde = false;
  bool             ondekiHizTaze        = false;
  float            ondekiAracHiziCms    = 0.0f;
  KarsiSeritDurumu karsiSerit           = KarsiSeritDurumu::BOS;
  float            karsiAracHiziCms     = 0.0f;
  float            karsiAracKonumYCm    = 0.0f;
  int16_t          bolgedekiAracSayisi  = 0;
  bool             hallBekliyor         = false;
  bool             sagKapiMesgul        = false;
};

// Tek bir loop() turunda olusan fiziksel sensor olaylari
struct KapiOlaylari {
  bool  hallTetiklendi       = false;
  bool  sagKapiyaGirildi     = false;
  bool  sagCikisHizsiz       = false;
  bool  ambulansOlculdu      = false;
  float ambulansHiziCms      = 0.0f;
  bool  ondekiAracOlculdu    = false;
  float ondekiAracHiziCms    = 0.0f;
  bool  konvoydanCikildi     = false;
  bool  karsiAracGirdi       = false;
  bool  karsiAracOlculdu     = false;
  float karsiAracHiziCms     = 0.0f;
  bool  karsiSeritBosaldi    = false;
  bool  virajYasagiBasladi   = false;
  bool  virajYasagiBitti     = false;
  bool  kapiZamanAsimiOldu   = false;
};

// Sollama karar motorunun urettigi nihai sonuc ve kinematik metrikler
struct SollamaKarari {
  bool     sollamaGuvenli          = false;
  uint16_t retNedeniMaskesi        = NEDEN_YOK;
  float    kullanilanAmbulansHizi  = 0.0f;  // cm/s
  float    gerekenSollamaSuresiSn  = 0.0f;  // saniye
  float    tahminiBitisKonumYCm    = 0.0f;  // cm (105 cm virajla kiyaslanir)
  float    mevcutMesafeCm          = 0.0f;  // cm (Y_B - 30)
  float    ttcSn                   = 0.0f;  // Time-to-Collision (saniye)
  bool     ttcGecerli              = false;
};

// Buyuk veri ve gunluk trafik istatistik sayaclari
struct GunlukIstatistik {
  uint32_t sagSeritAracSayisi    = 0;
  uint32_t karsiSeritAracSayisi  = 0;
  uint32_t ambulansGecisSayisi   = 0;
  uint32_t yesilKararSayisi      = 0;
  uint32_t kirmiziKararSayisi    = 0;
  uint32_t retManuelSayisi       = 0;
  uint32_t retKonvoySayisi       = 0;
  uint32_t retKarsiAracSayisi    = 0;
  uint32_t retHizFarkiSayisi     = 0;
  uint32_t retVirajSayisi        = 0;
  float    hizToplamiCms         = 0.0f;
  uint32_t hizOrnekSayisi        = 0;
  float    maksimumHizCms        = 0.0f;
};
