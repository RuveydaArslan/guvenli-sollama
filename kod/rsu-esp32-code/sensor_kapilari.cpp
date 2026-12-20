#include "sensor_kapilari.h"

#include <Arduino.h>

#include "ayarlar.h"

namespace {

enum KanalIndeksi : uint8_t {
  KANAL_HALL   = 0,
  KANAL_IR1    = 1,
  KANAL_IR2    = 2,
  KANAL_IR3    = 3,
  KANAL_IR4    = 4,
  KANAL_IR5    = 5,
  KANAL_SAYISI = 6,
};

struct KanalAyari {
  uint8_t  pin;
  uint32_t kilitSuresiMs;
  uint32_t bosKalmaSuresiMs;
};

constexpr KanalAyari kKanalAyarlari[KANAL_SAYISI] = {
    {Ayarlar::PIN_HALL_AMBULANS, Ayarlar::HALL_KILIT_SURESI_MS, Ayarlar::HALL_BOS_KALMA_SURESI_MS},
    {Ayarlar::PIN_IR1_SAG_GIRIS, Ayarlar::IR_KILIT_SURESI_MS, Ayarlar::IR_BOS_KALMA_SURESI_MS},
    {Ayarlar::PIN_IR2_SAG_CIKIS, Ayarlar::IR_KILIT_SURESI_MS, Ayarlar::IR_BOS_KALMA_SURESI_MS},
    {Ayarlar::PIN_IR3_KONVOY_CIKIS, Ayarlar::IR_KILIT_SURESI_MS, Ayarlar::IR_BOS_KALMA_SURESI_MS},
    {Ayarlar::PIN_IR4_KARSI_CIKIS, Ayarlar::IR_KILIT_SURESI_MS, Ayarlar::IR_BOS_KALMA_SURESI_MS},
    {Ayarlar::PIN_IR5_KARSI_GIRIS, Ayarlar::IR_KILIT_SURESI_MS, Ayarlar::IR_BOS_KALMA_SURESI_MS},
};

struct KanalKesmeDurumu {
  volatile bool     hazir        = true;
  volatile bool     bekleyenOlay = false;
  volatile uint32_t olayZamaniUs = 0;
};

struct KanalKurulumTakibi {
  uint32_t sonOlayZamaniMs  = 0;
  uint32_t bosKalmaBaslangicMs = 0;
};

portMUX_TYPE       sKesmeKilidi = portMUX_INITIALIZER_UNLOCKED;
KanalKesmeDurumu   sKesme[KANAL_SAYISI];
KanalKurulumTakibi sKurulum[KANAL_SAYISI];

// --- Sag Serit ve Ambulans Durum Degiskenleri ---
bool     sHallBekliyor         = false;
uint32_t sHallBaslangicMs      = 0;

bool     sSagKapiMesgul        = false;
bool     sKapidakiAmbulansMi   = false;
uint32_t sSagKapiGirisUs       = 0;
uint32_t sSagKapiGirisMs       = 0;

bool     sAmbulansAktif         = false;
float    sAmbulansHiziCms       = 0.0f;
uint32_t sAmbulansAktifMs       = 0;
float    sAmbulansKonumYCm      = 0.0f;
bool     sVirajYasakAktif       = false;
uint32_t sVirajYasakBaslangicMs = 0;

bool     sOndekiHizVar         = false;
float    sOndekiAracHiziCms    = 0.0f;

int16_t  sBolgedekiAracSayisi  = 0;

// --- Karsi Serit (Sol Serit) Durum Degiskenleri ---
KarsiSeritDurumu sKarsiSeritDurumu  = KarsiSeritDurumu::BOS;
uint32_t         sKarsiKapiGirisUs  = 0;
uint32_t         sKarsiKapiGirisMs  = 0;
float            sKarsiAracHiziCms  = 0.0f;
uint32_t         sKarsiTakipRefMs   = 0;
float            sKarsiAracKonumYCm = 0.0f;

// --- Donanim Kesme (ISR) Fonksiyonlari ---
inline void IRAM_ATTR kesmeYakala(uint8_t kanalIdx) {
  portENTER_CRITICAL_ISR(&sKesmeKilidi);
  if (sKesme[kanalIdx].hazir) {
    sKesme[kanalIdx].hazir        = false;
    sKesme[kanalIdx].bekleyenOlay = true;
    sKesme[kanalIdx].olayZamaniUs = micros();
  }
  portEXIT_CRITICAL_ISR(&sKesmeKilidi);
}

void IRAM_ATTR isrHall() { kesmeYakala(KANAL_HALL); }
void IRAM_ATTR isrIr1()  { kesmeYakala(KANAL_IR1); }
void IRAM_ATTR isrIr2()  { kesmeYakala(KANAL_IR2); }
void IRAM_ATTR isrIr3()  { kesmeYakala(KANAL_IR3); }
void IRAM_ATTR isrIr4()  { kesmeYakala(KANAL_IR4); }
void IRAM_ATTR isrIr5()  { kesmeYakala(KANAL_IR5); }

float hiziSinirlaCms(float hizCms) {
  if (hizCms < Ayarlar::MIN_GECERLI_HIZ_CMS) {
    return Ayarlar::MIN_GECERLI_HIZ_CMS;
  }
  if (hizCms > Ayarlar::MAKS_GECERLI_HIZ_CMS) {
    return Ayarlar::MAKS_GECERLI_HIZ_CMS;
  }
  return hizCms;
}

bool kapiHiziHesaplaCms(uint32_t girisUs, uint32_t cikisUs, float& hesaplananHizCms) {
  const int32_t sureFarkiUs = static_cast<int32_t>(cikisUs - girisUs);
  if (sureFarkiUs <= 0) {
    return false;
  }
  const float hamHiz = (Ayarlar::KAPI_MESAFESI_CM * 1000000.0f) / static_cast<float>(sureFarkiUs);
  hesaplananHizCms   = hiziSinirlaCms(hamHiz);
  return true;
}

// Arac sensorun onunden tamamen gecene kadar kanali tekrar tetiklenmeye kapali tutar
void kanallariYenidenKur(uint32_t simdiMs) {
  for (uint8_t i = 0; i < KANAL_SAYISI; ++i) {
    bool suAnHazir = false;
    portENTER_CRITICAL(&sKesmeKilidi);
    suAnHazir = sKesme[i].hazir;
    portEXIT_CRITICAL(&sKesmeKilidi);

    if (suAnHazir) {
      sKurulum[i].bosKalmaBaslangicMs = 0;
      continue;
    }

    if (digitalRead(kKanalAyarlari[i].pin) == HIGH) {
      if (sKurulum[i].bosKalmaBaslangicMs == 0) {
        sKurulum[i].bosKalmaBaslangicMs = simdiMs;
      }
      const bool yeterinceBosKaldi =
          (simdiMs - sKurulum[i].bosKalmaBaslangicMs) >= kKanalAyarlari[i].bosKalmaSuresiMs;
      const bool kilitSuresiDoldu =
          (simdiMs - sKurulum[i].sonOlayZamaniMs) >= kKanalAyarlari[i].kilitSuresiMs;

      if (yeterinceBosKaldi && kilitSuresiDoldu) {
        portENTER_CRITICAL(&sKesmeKilidi);
        sKesme[i].hazir = true;
        portEXIT_CRITICAL(&sKesmeKilidi);
        sKurulum[i].bosKalmaBaslangicMs = 0;
      }
    } else {
      // Arac govdesi hala sensor onunde -> bos kalma sayacini sifirla
      sKurulum[i].bosKalmaBaslangicMs = 0;
    }
  }
}

}  // namespace

void sensorKapilariBaslat() {
  for (uint8_t i = 0; i < KANAL_SAYISI; ++i) {
    pinMode(kKanalAyarlari[i].pin, INPUT_PULLUP);
    sKesme[i].hazir                 = true;
    sKesme[i].bekleyenOlay          = false;
    sKesme[i].olayZamaniUs          = 0;
    sKurulum[i].sonOlayZamaniMs     = 0;
    sKurulum[i].bosKalmaBaslangicMs = 0;
  }

  attachInterrupt(digitalPinToInterrupt(Ayarlar::PIN_HALL_AMBULANS), isrHall, FALLING);
  attachInterrupt(digitalPinToInterrupt(Ayarlar::PIN_IR1_SAG_GIRIS), isrIr1, FALLING);
  attachInterrupt(digitalPinToInterrupt(Ayarlar::PIN_IR2_SAG_CIKIS), isrIr2, FALLING);
  attachInterrupt(digitalPinToInterrupt(Ayarlar::PIN_IR3_KONVOY_CIKIS), isrIr3, FALLING);
  attachInterrupt(digitalPinToInterrupt(Ayarlar::PIN_IR4_KARSI_CIKIS), isrIr4, FALLING);
  attachInterrupt(digitalPinToInterrupt(Ayarlar::PIN_IR5_KARSI_GIRIS), isrIr5, FALLING);
}

void sensorKapilariGuncelle(uint32_t simdiMs, KapiOlaylari& olaylar) {
  olaylar = KapiOlaylari{};

  // 1) Kesmelerde biriken olaylari guvenli (atomik) bicimde yerel diziye al
  bool     tetiklendi[KANAL_SAYISI]  = {false};
  uint32_t zamanlarUs[KANAL_SAYISI]  = {0};

  portENTER_CRITICAL(&sKesmeKilidi);
  for (uint8_t i = 0; i < KANAL_SAYISI; ++i) {
    if (sKesme[i].bekleyenOlay) {
      tetiklendi[i]          = true;
      zamanlarUs[i]          = sKesme[i].olayZamaniUs;
      sKesme[i].bekleyenOlay = false;
    }
  }
  portEXIT_CRITICAL(&sKesmeKilidi);

  for (uint8_t i = 0; i < KANAL_SAYISI; ++i) {
    if (tetiklendi[i]) {
      sKurulum[i].sonOlayZamaniMs     = simdiMs;
      sKurulum[i].bosKalmaBaslangicMs = 0;
    }
  }

  // 2) Fiziksel gecis sirasina gore isle:
  //    Hall (17 cm) -> IR-1 (20 cm) -> IR-2 (30 cm) -> IR-3 (85 cm)
  //    IR-5 (105 cm) -> IR-4 (95 cm)

  if (tetiklendi[KANAL_HALL]) {
    sHallBekliyor          = true;
    sHallBaslangicMs       = simdiMs;
    olaylar.hallTetiklendi = true;
  }

  if (tetiklendi[KANAL_IR1]) {
    olaylar.sagKapiyaGirildi = true;
    if (!sSagKapiMesgul) {
      sSagKapiMesgul  = true;
      sSagKapiGirisUs = zamanlarUs[KANAL_IR1];
      sSagKapiGirisMs = simdiMs;
      if (sHallBekliyor) {
        sKapidakiAmbulansMi = true;
        sHallBekliyor       = false;
      } else {
        sKapidakiAmbulansMi = false;
      }
    }
  }

  if (tetiklendi[KANAL_IR2]) {
    // IR-2'den gecen her arac (ambulans dahil) sollama bolgesi sayacini +1 arttirir
    ++sBolgedekiAracSayisi;

    if (sSagKapiMesgul) {
      float olculenHiz = 0.0f;
      if (kapiHiziHesaplaCms(sSagKapiGirisUs, zamanlarUs[KANAL_IR2], olculenHiz)) {
        if (sKapidakiAmbulansMi) {
          sAmbulansAktif          = true;
          sAmbulansHiziCms        = olculenHiz;
          sAmbulansAktifMs        = simdiMs;
          sAmbulansKonumYCm       = Ayarlar::SAG_KAPI_CIKIS_Y_CM;
          sVirajYasakAktif        = false;
          olaylar.ambulansOlculdu = true;
          olaylar.ambulansHiziCms = olculenHiz;
        } else {
          sOndekiHizVar             = true;
          sOndekiAracHiziCms        = olculenHiz;
          olaylar.ondekiAracOlculdu = true;
          olaylar.ondekiAracHiziCms = olculenHiz;
        }
      } else {
        olaylar.sagCikisHizsiz = true;
      }
      sSagKapiMesgul      = false;
      sKapidakiAmbulansMi = false;
    } else {
      olaylar.sagCikisHizsiz = true;
    }
  }

  // IR-3 kontrolunden once ambulansin tahmini canli konumunu Y_A(t) guncelle
  if (sAmbulansAktif) {
    const float gecenAmbSn = static_cast<float>(simdiMs - sAmbulansAktifMs) / 1000.0f;
    sAmbulansKonumYCm      = Ayarlar::SAG_KAPI_CIKIS_Y_CM + (sAmbulansHiziCms * gecenAmbSn);
  }

  if (tetiklendi[KANAL_IR3]) {
    olaylar.konvoydanCikildi = true;
    if (sBolgedekiAracSayisi > 0) {
      --sBolgedekiAracSayisi;
    }

    // Hibrit Viraj Yasagi (Tetik 1 - Gercek IR-3):
    // Ambulans aktifken ya bolgedeki son arac ciktiysa (sayac=0) ya da tahmini Y_A >= 55 cm ise
    // bu gecis ambulansa aittir -> viraj yasak bolgesi (KIRMIZI) baslatilir.
    if (sAmbulansAktif && !sVirajYasakAktif &&
        (sBolgedekiAracSayisi == 0 || sAmbulansKonumYCm >= Ayarlar::VIRAJ_IR3_MIN_AMBULANS_Y_CM)) {
      sVirajYasakAktif           = true;
      sVirajYasakBaslangicMs     = simdiMs;
      sAmbulansAktif             = false;
      sAmbulansKonumYCm          = Ayarlar::KONVOY_CIKIS_Y_CM;
      olaylar.virajYasagiBasladi = true;
    }

    // Sollama bolgesi tamamen bosaldiysa aktif ambulans ve eski ondeki arac hizini temizle
    if (sBolgedekiAracSayisi == 0) {
      sAmbulansAktif = false;
      sOndekiHizVar  = false;
    }
  }

  if (tetiklendi[KANAL_IR5]) {
    sKarsiSeritDurumu       = KarsiSeritDurumu::KAPIDA;
    sKarsiKapiGirisUs       = zamanlarUs[KANAL_IR5];
    sKarsiKapiGirisMs       = simdiMs;
    sKarsiAracKonumYCm      = Ayarlar::VIRAJ_BASLANGIC_Y_CM;
    olaylar.karsiAracGirdi  = true;
  }

  if (tetiklendi[KANAL_IR4]) {
    float karsiHiz = Ayarlar::VARSAYILAN_KARSI_HIZ_CMS;
    if (sKarsiSeritDurumu == KarsiSeritDurumu::KAPIDA) {
      kapiHiziHesaplaCms(sKarsiKapiGirisUs, zamanlarUs[KANAL_IR4], karsiHiz);
    }
    sKarsiSeritDurumu        = KarsiSeritDurumu::TAKIPTE;
    sKarsiAracHiziCms        = karsiHiz;
    sKarsiTakipRefMs         = simdiMs;
    sKarsiAracKonumYCm       = Ayarlar::KARSI_KAPI_CIKIS_Y_CM;
    olaylar.karsiAracOlculdu = true;
    olaylar.karsiAracHiziCms = karsiHiz;
  }

  // 3) Fail-safe zaman asimlari ve karsi arac sabit hizli canli konum guncellemesi
  if (sHallBekliyor && (simdiMs - sHallBaslangicMs) >= Ayarlar::HALL_BEKLEME_ZAMAN_ASIMI_MS) {
    sHallBekliyor              = false;
    olaylar.kapiZamanAsimiOldu = true;
  }

  if (sSagKapiMesgul && (simdiMs - sSagKapiGirisMs) >= Ayarlar::KAPI_ZAMAN_ASIMI_MS) {
    sSagKapiMesgul             = false;
    sKapidakiAmbulansMi        = false;
    olaylar.kapiZamanAsimiOldu = true;
  }

  // Hibrit Viraj Yasagi (Tetik 2 - Emniyet Agi):
  // Ambulans sol seritte kalip IR-3'u atlasa bile tahmini Y_A(t) >= 105 cm olunca viraj yasagi baslar
  if (sAmbulansAktif) {
    if (!sVirajYasakAktif && sAmbulansKonumYCm >= Ayarlar::VIRAJ_BASLANGIC_Y_CM) {
      sVirajYasakAktif           = true;
      sVirajYasakBaslangicMs     = simdiMs;
      sAmbulansAktif             = false;
      olaylar.virajYasagiBasladi = true;
    } else if ((simdiMs - sAmbulansAktifMs) >= Ayarlar::AMBULANS_AKTIF_SURE_MS) {
      sAmbulansAktif    = false;
      sAmbulansKonumYCm = 0.0f;
    }
  }

  // Viraj yasak suresi (3.5 sn) dolunca otomatik serbest birak
  if (sVirajYasakAktif && (simdiMs - sVirajYasakBaslangicMs) >= Ayarlar::VIRAJ_YASAK_SURESI_MS) {
    sVirajYasakAktif         = false;
    sAmbulansKonumYCm        = 0.0f;
    olaylar.virajYasagiBitti = true;
  }

  if (sKarsiSeritDurumu == KarsiSeritDurumu::KAPIDA) {
    if ((simdiMs - sKarsiKapiGirisMs) >= Ayarlar::KAPI_ZAMAN_ASIMI_MS) {
      sKarsiSeritDurumu          = KarsiSeritDurumu::BOS;
      sKarsiAracHiziCms          = 0.0f;
      sKarsiAracKonumYCm         = 0.0f;
      olaylar.kapiZamanAsimiOldu = true;
      olaylar.karsiSeritBosaldi  = true;
    }
  } else if (sKarsiSeritDurumu == KarsiSeritDurumu::TAKIPTE) {
    const float gecenSn = static_cast<float>(simdiMs - sKarsiTakipRefMs) / 1000.0f;
    sKarsiAracKonumYCm  = Ayarlar::KARSI_KAPI_CIKIS_Y_CM - (sKarsiAracHiziCms * gecenSn);

    const bool konumlaBosaldi = (sKarsiAracKonumYCm <= Ayarlar::KARSI_SERIT_BOSALMA_Y_CM);
    const bool sureyleBosaldi = (simdiMs - sKarsiTakipRefMs) >= Ayarlar::KARSI_ARAC_MAKS_TAKIP_MS;
    if (konumlaBosaldi || sureyleBosaldi) {
      sKarsiSeritDurumu         = KarsiSeritDurumu::BOS;
      sKarsiAracHiziCms         = 0.0f;
      sKarsiAracKonumYCm        = 0.0f;
      olaylar.karsiSeritBosaldi = true;
    }
  }

  // 4) Govde boslugu korumali kanal yeniden kurulumu
  kanallariYenidenKur(simdiMs);
}

YolDurumu sensorKapilariYolDurumuAl(uint32_t simdiMs) {
  (void)simdiMs;
  YolDurumu yol{};
  yol.mod                  = sAmbulansAktif ? CalismaModu::AKTIF_AMBULANS : CalismaModu::CANLI_BEKLEME;
  yol.ambulansHiziOlculdu  = sAmbulansAktif;
  yol.ambulansHiziCms      = sAmbulansAktif ? sAmbulansHiziCms : 0.0f;
  yol.ambulansKonumYCm     = (sAmbulansAktif || sVirajYasakAktif) ? sAmbulansKonumYCm : 0.0f;
  yol.virajYasakBolgesinde = sVirajYasakAktif;

  // Son giren normal aracin hizi bolge tamamen bosalana (IR-3 ile 0 olana) kadar sure siniri olmadan korunur.
  // Ambulans bolgedeyken ondeki aracin da var sayilmasi icin bolgede en az 2 arac olmali.
  const int16_t gerekenArac   = sAmbulansAktif ? 2 : 1;
  yol.ondekiHizTaze           = sOndekiHizVar && (sBolgedekiAracSayisi >= gerekenArac);
  yol.ondekiAracHiziCms       = yol.ondekiHizTaze ? sOndekiAracHiziCms : 0.0f;

  yol.karsiSerit          = sKarsiSeritDurumu;
  yol.karsiAracHiziCms    = sKarsiAracHiziCms;
  yol.karsiAracKonumYCm   = sKarsiAracKonumYCm;
  yol.bolgedekiAracSayisi = sBolgedekiAracSayisi;
  yol.hallBekliyor        = sHallBekliyor;
  yol.sagKapiMesgul       = sSagKapiMesgul;
  return yol;
}

void sensorKapilariSayaciSifirla() {
  sBolgedekiAracSayisi = 0;
  sAmbulansAktif       = false;
  sAmbulansKonumYCm    = 0.0f;
  sVirajYasakAktif     = false;
  sOndekiHizVar        = false;
}

void sensorKapilariSayacAyarla(int16_t yeniSayi) {
  sBolgedekiAracSayisi = (yeniSayi < 0) ? 0 : yeniSayi;
}

void sensorKapilariOndekiAracSimuleEt(float hizCms, uint32_t simdiMs) {
  (void)simdiMs;
  sOndekiHizVar      = true;
  sOndekiAracHiziCms = hiziSinirlaCms(hizCms);
  ++sBolgedekiAracSayisi;
}

void sensorKapilariAmbulansSimuleEt(float hizCms, uint32_t simdiMs) {
  sAmbulansAktif    = true;
  sAmbulansHiziCms  = hiziSinirlaCms(hizCms);
  sAmbulansAktifMs  = simdiMs;
  sAmbulansKonumYCm = Ayarlar::SAG_KAPI_CIKIS_Y_CM;
  sVirajYasakAktif  = false;
  ++sBolgedekiAracSayisi;
}

void sensorKapilariKarsiAracSimuleEt(float hizCms, uint32_t simdiMs) {
  sKarsiSeritDurumu  = KarsiSeritDurumu::TAKIPTE;
  sKarsiAracHiziCms  = hiziSinirlaCms(hizCms);
  sKarsiTakipRefMs   = simdiMs;
  sKarsiAracKonumYCm = Ayarlar::KARSI_KAPI_CIKIS_Y_CM;
}

void sensorKapilariHepsiniTemizle() {
  sHallBekliyor        = false;
  sSagKapiMesgul       = false;
  sKapidakiAmbulansMi  = false;
  sAmbulansAktif       = false;
  sAmbulansHiziCms     = 0.0f;
  sAmbulansKonumYCm    = 0.0f;
  sVirajYasakAktif     = false;
  sOndekiHizVar        = false;
  sOndekiAracHiziCms   = 0.0f;
  sBolgedekiAracSayisi = 0;
  sKarsiSeritDurumu    = KarsiSeritDurumu::BOS;
  sKarsiAracHiziCms    = 0.0f;
  sKarsiAracKonumYCm   = 0.0f;
}
