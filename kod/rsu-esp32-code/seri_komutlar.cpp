#include "seri_komutlar.h"

#include <Arduino.h>
#include <stdlib.h>
#include <string.h>

#include "ayarlar.h"
#include "istatistik_yoneticisi.h"
#include "sensor_kapilari.h"
#include "sollama_motoru.h"

namespace {

constexpr size_t kSatirTamponBoyutu = 96;
char   sSatirTamponu[kSatirTamponBoyutu];
size_t sSatirUzunlugu = 0;

void bosluklariTemizle(char* metin) {
  size_t uzunluk = strlen(metin);
  while (uzunluk > 0 &&
         (metin[uzunluk - 1] == '\r' || metin[uzunluk - 1] == '\n' ||
          metin[uzunluk - 1] == ' ' || metin[uzunluk - 1] == '\t')) {
    metin[--uzunluk] = '\0';
  }
  size_t baslangic = 0;
  while (metin[baslangic] == ' ' || metin[baslangic] == '\t') {
    ++baslangic;
  }
  if (baslangic > 0) {
    memmove(metin, metin + baslangic, uzunluk - baslangic + 1);
  }
}

void komutuIsle(
    const char* satir,
    uint32_t simdiMs,
    SistemAyarlari& ayar,
    bool& otomatikYazdir,
    bool& detayLog,
    SeriKomutSonucu& sonuc) {
  if (satir[0] == '\0') {
    return;
  }

  if (strcmp(satir, "yardim") == 0 || strcmp(satir, "help") == 0 || strcmp(satir, "?") == 0) {
    seriYardimYazdir();
    return;
  }

  if (strcmp(satir, "durum") == 0) {
    sonuc.durumIstendi = true;
    return;
  }

  if (strcmp(satir, "istatistik") == 0) {
    seriIstatistikYazdir();
    return;
  }

  if (strcmp(satir, "manuel ac") == 0) {
    ayar.manuelYasakAktif = true;
    Serial.println(F("[KOMUT] Manuel acil yasak: ACIK"));
    return;
  }

  if (strcmp(satir, "manuel kapat") == 0) {
    ayar.manuelYasakAktif = false;
    Serial.println(F("[KOMUT] Manuel acil yasak: KAPALI"));
    return;
  }

  if (strcmp(satir, "detay ac") == 0) {
    detayLog = true;
    Serial.println(F("[KOMUT] Detayli log (IR-1 + kinematik): ACIK"));
    return;
  }

  if (strcmp(satir, "detay kapat") == 0) {
    detayLog = false;
    Serial.println(F("[KOMUT] Detayli log: KAPALI"));
    return;
  }

  if (strcmp(satir, "oto ac") == 0) {
    otomatikYazdir = true;
    Serial.println(F("[KOMUT] Periyodik durum akisi: ACIK"));
    return;
  }

  if (strcmp(satir, "oto kapat") == 0) {
    otomatikYazdir = false;
    Serial.println(F("[KOMUT] Periyodik durum akisi: KAPALI"));
    return;
  }

  if (strcmp(satir, "sifirla") == 0) {
    sensorKapilariSayaciSifirla();
    sonuc.yolDegisti = true;
    Serial.println(F("[KOMUT] Konvoy sayaci sifirlandi (0)"));
    return;
  }

  if (strcmp(satir, "istatistik sifirla") == 0) {
    istatistikSifirla();
    sonuc.istatistikSifirlandi = true;
    Serial.println(F("[KOMUT] NVS istatistikleri sifirlandi"));
    return;
  }

  if (strncmp(satir, "k ", 2) == 0) {
    const float yeniK = atof(satir + 2);
    if (yeniK >= 0.5f && yeniK <= 5.0f) {
      ayar.guvenlikKatsayisi = yeniK;
      Serial.printf("[KOMUT] Guvenlik katsayisi k = %.2f\n", ayar.guvenlikKatsayisi);
    } else {
      Serial.println(F("[HATA] k 0.50..5.00 arasinda olmali"));
    }
    return;
  }

  if (strncmp(satir, "maks ", 5) == 0) {
    const int yeniMaks = atoi(satir + 5);
    if (yeniMaks >= 1 && yeniMaks <= 10) {
      ayar.maksKonvoyArac = static_cast<uint8_t>(yeniMaks);
      Serial.printf("[KOMUT] Maks konvoy = %u arac\n", ayar.maksKonvoyArac);
    } else {
      Serial.println(F("[HATA] Konvoy limiti 1..10 arasinda olmali"));
    }
    return;
  }

  // --- Sensor olmadan hizli karar motoru test komutlari ---
  if (strncmp(satir, "sim ambulans ", 13) == 0) {
    const float hiz = atof(satir + 13);
    sensorKapilariAmbulansSimuleEt(hiz, simdiMs);
    sonuc.yolDegisti = true;
    Serial.printf("[SIM] Ambulans = %.1f cm/s (%.0f km/h)\n", hiz, hizCmsToGercekKmh(hiz));
    return;
  }

  if (strncmp(satir, "sim ondeki ", 11) == 0) {
    const float hiz = atof(satir + 11);
    sensorKapilariOndekiAracSimuleEt(hiz, simdiMs);
    sonuc.yolDegisti = true;
    Serial.printf("[SIM] Ondeki = %.1f cm/s (%.0f km/h)\n", hiz, hizCmsToGercekKmh(hiz));
    return;
  }

  if (strncmp(satir, "sim karsi ", 10) == 0) {
    const float hiz = atof(satir + 10);
    sensorKapilariKarsiAracSimuleEt(hiz, simdiMs);
    sonuc.yolDegisti = true;
    Serial.printf("[SIM] Karsi = %.1f cm/s (%.0f km/h)\n", hiz, hizCmsToGercekKmh(hiz));
    return;
  }

  if (strncmp(satir, "sim konvoy ", 11) == 0) {
    const int sayi = atoi(satir + 11);
    sensorKapilariSayacAyarla(static_cast<int16_t>(sayi));
    sonuc.yolDegisti = true;
    Serial.printf("[SIM] Konvoy sayaci = %d\n", sayi);
    return;
  }

  if (strcmp(satir, "sim temizle") == 0) {
    sensorKapilariHepsiniTemizle();
    ayar.manuelYasakAktif = false;
    sonuc.yolDegisti      = true;
    Serial.println(F("[SIM] Tumu temizlendi"));
    return;
  }

  Serial.printf("[UYARI] Bilinmeyen komut: '%s' ('yardim' yazin)\n", satir);
}

}  // namespace

void seriBaslangicYazdir(const SistemAyarlari& ayar) {
  Serial.println();
  Serial.printf("=== RSU ESP32 HAZIR | IR3=%.0fcm | k=%.2f | Konvoy=%u ===\n",
                Ayarlar::KONVOY_CIKIS_Y_CM, ayar.guvenlikKatsayisi, ayar.maksKonvoyArac);
  Serial.println(F("Komutlar: 'durum', 'istatistik', 'yardim' (Sessiz olay modu aktif)"));
}

void seriYardimYazdir() {
  Serial.println(F("\n--- KOMUTLAR ---"));
  Serial.println(F("durum | istatistik | sifirla | istatistik sifirla"));
  Serial.println(F("manuel ac/kapat | detay ac/kapat | oto ac/kapat"));
  Serial.println(F("k <deger> | maks <sayi>"));
  Serial.println(F("sim ambulans/ondeki/karsi <cm/s> | sim konvoy <n> | sim temizle\n"));
}

SeriKomutSonucu seriKomutlariGuncelle(
    uint32_t simdiMs,
    SistemAyarlari& ayar,
    bool& otomatikYazdir,
    bool& detayLog) {
  SeriKomutSonucu sonuc{};

  while (Serial.available() > 0) {
    const char karakter = static_cast<char>(Serial.read());
    if (karakter == '\n' || karakter == '\r') {
      if (sSatirUzunlugu > 0) {
        sSatirTamponu[sSatirUzunlugu] = '\0';
        bosluklariTemizle(sSatirTamponu);
        komutuIsle(sSatirTamponu, simdiMs, ayar, otomatikYazdir, detayLog, sonuc);
        sSatirUzunlugu = 0;
      }
    } else if (sSatirUzunlugu + 1 < kSatirTamponBoyutu) {
      sSatirTamponu[sSatirUzunlugu++] = karakter;
    }
  }

  return sonuc;
}

void seriKapiOlaylariniYazdir(
    const KapiOlaylari& olaylar,
    int16_t bolgedekiAracSayisi,
    uint8_t maksKonvoyArac,
    bool detayLog) {
  if (olaylar.hallTetiklendi) {
    Serial.println(F("[HALL]     Ambulans algilandi"));
  }
  if (detayLog && olaylar.sagKapiyaGirildi) {
    Serial.println(F("[IR-1]     Sag kapi giris (t1)"));
  }
  if (olaylar.ambulansOlculdu) {
    Serial.printf("[AMBULANS] %.1f cm/s (%.0f km/h) | Bolge: %d/%u\n",
                  olaylar.ambulansHiziCms, hizCmsToGercekKmh(olaylar.ambulansHiziCms),
                  bolgedekiAracSayisi, maksKonvoyArac);
  }
  if (olaylar.ondekiAracOlculdu) {
    Serial.printf("[ONDEKI]   %.1f cm/s (%.0f km/h) | Bolge: %d/%u\n",
                  olaylar.ondekiAracHiziCms, hizCmsToGercekKmh(olaylar.ondekiAracHiziCms),
                  bolgedekiAracSayisi, maksKonvoyArac);
  }
  if (olaylar.sagCikisHizsiz) {
    Serial.printf("[BOLGE +1] Bolge: %d/%u\n", bolgedekiAracSayisi, maksKonvoyArac);
  }
  if (olaylar.konvoydanCikildi) {
    Serial.printf("[CIKIS -1] IR-3 (85cm) | Bolge: %d/%u\n", bolgedekiAracSayisi, maksKonvoyArac);
  }
  if (olaylar.karsiAracGirdi) {
    Serial.println(F("[KARSI]    Giris (IR-5) -> Fail-Safe"));
  }
  if (olaylar.karsiAracOlculdu) {
    Serial.printf("[KARSI]    %.1f cm/s (%.0f km/h)\n",
                  olaylar.karsiAracHiziCms, hizCmsToGercekKmh(olaylar.karsiAracHiziCms));
  }
  if (olaylar.karsiSeritBosaldi) {
    Serial.println(F("[KARSI]    Serit bosaldi"));
  }
  if (olaylar.virajYasagiBasladi) {
    Serial.printf("[VIRAJ]    Yasak bolgeye girildi (%.1f sn KIRMIZI)\n",
                  static_cast<float>(Ayarlar::VIRAJ_YASAK_SURESI_MS) / 1000.0f);
  }
  if (olaylar.virajYasagiBitti) {
    Serial.println(F("[VIRAJ]    Yasak bolgeden cikildi"));
  }
  if (olaylar.kapiZamanAsimiOldu) {
    Serial.println(F("[FAILSAFE] Yarim kapi temizlendi"));
  }
}

void seriKararDegisiminiYazdir(
    const SollamaKarari& karar,
    const YolDurumu& yol,
    const SistemAyarlari& ayar,
    bool detayLog) {
  if (karar.sollamaGuvenli) {
    Serial.printf("[KARAR]    YESIL   | Bolge: %d/%u\n",
                  yol.bolgedekiAracSayisi, ayar.maksKonvoyArac);
  } else {
    char nedenler[160];
    retNedenleriniMetneCevir(karar.retNedeniMaskesi, nedenler, sizeof(nedenler));

    if (karar.ttcGecerli) {
      Serial.printf("[KARAR]    KIRMIZI -> %s (TTC: %.2fs)\n", nedenler, karar.ttcSn);
    } else if (karar.retNedeniMaskesi & NEDEN_KONVOY_DOLU) {
      Serial.printf("[KARAR]    KIRMIZI -> %s (%d/%u)\n",
                    nedenler, yol.bolgedekiAracSayisi, ayar.maksKonvoyArac);
    } else {
      Serial.printf("[KARAR]    KIRMIZI -> %s\n", nedenler);
    }
  }

  if (detayLog) {
    Serial.printf("           vA=%.1f | tSol=%.2fs | Ybitis=%.0fcm | Mod=%s\n",
                  karar.kullanilanAmbulansHizi, karar.gerekenSollamaSuresiSn,
                  karar.tahminiBitisKonumYCm,
                  (yol.mod == CalismaModu::AKTIF_AMBULANS) ? "AKTIF" : "BEKLE");
  }
}

void seriDurumYazdir(
    const SollamaKarari& karar,
    const YolDurumu& yol,
    const SistemAyarlari& ayar) {
  char nedenler[160];
  retNedenleriniMetneCevir(karar.retNedeniMaskesi, nedenler, sizeof(nedenler));

  const char* karsiMetni = "BOS";
  if (yol.karsiSerit == KarsiSeritDurumu::KAPIDA)  karsiMetni = "KAPIDA";
  if (yol.karsiSerit == KarsiSeritDurumu::TAKIPTE) karsiMetni = "TAKIPTE";

  Serial.println(F("--- ANLIK DURUM ---"));
  Serial.printf("Karar    : %s (Neden: %s) | Mod: %s\n",
                karar.sollamaGuvenli ? "YESIL" : "KIRMIZI",
                nedenler,
                (yol.mod == CalismaModu::AKTIF_AMBULANS) ? "AKTIF" : "BEKLEME");
  Serial.printf("Yol      : vA=%.1f | vOn=%s%.1f | Karsi=%s(Y=%.0f,vB=%.1f) | Bolge=%d/%u\n",
                karar.kullanilanAmbulansHizi,
                yol.ondekiHizTaze ? "" : "(yok)",
                yol.ondekiHizTaze ? yol.ondekiAracHiziCms : 0.0f,
                karsiMetni, yol.karsiAracKonumYCm, yol.karsiAracHiziCms,
                yol.bolgedekiAracSayisi, ayar.maksKonvoyArac);
  Serial.printf("Ayarlar  : k=%.2f | Manuel=%s\n",
                ayar.guvenlikKatsayisi, ayar.manuelYasakAktif ? "ACIK" : "KAPALI");
}

void seriIstatistikYazdir() {
  const GunlukIstatistik ist        = istatistikOku();
  const float            ortHizCms  = istatistikOrtalamaHizCmsAl();
  const uint32_t         toplamArac = ist.sagSeritAracSayisi + ist.karsiSeritAracSayisi;

  Serial.println(F("\n--- ISTATISTIKLER ---"));
  Serial.printf("Araclar  : Toplam=%lu (Sag:%lu | Karsi:%lu | Ambulans:%lu)\n",
                static_cast<unsigned long>(toplamArac),
                static_cast<unsigned long>(ist.sagSeritAracSayisi),
                static_cast<unsigned long>(ist.karsiSeritAracSayisi),
                static_cast<unsigned long>(ist.ambulansGecisSayisi));
  Serial.printf("Hiz      : Ort=%.1f cm/s (%.0f km/h) | Maks=%.1f cm/s (%.0f km/h)\n",
                ortHizCms, hizCmsToGercekKmh(ortHizCms),
                ist.maksimumHizCms, hizCmsToGercekKmh(ist.maksimumHizCms));
  Serial.printf("Kararlar : YESIL=%lu | KIRMIZI=%lu\n",
                static_cast<unsigned long>(ist.yesilKararSayisi),
                static_cast<unsigned long>(ist.kirmiziKararSayisi));
  Serial.printf("Retler   : Karsi=%lu Konvoy=%lu Manuel=%lu Hiz=%lu Viraj=%lu\n\n",
                static_cast<unsigned long>(ist.retKarsiAracSayisi),
                static_cast<unsigned long>(ist.retKonvoySayisi),
                static_cast<unsigned long>(ist.retManuelSayisi),
                static_cast<unsigned long>(ist.retHizFarkiSayisi),
                static_cast<unsigned long>(ist.retVirajSayisi));
}
