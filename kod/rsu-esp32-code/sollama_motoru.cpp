#include "sollama_motoru.h"

#include <string.h>

#include "ayarlar.h"

namespace {

void nedenMetniEkle(char* tampon, size_t tamponBoyutu, const char* metin, bool& ilkMi) {
  if (tamponBoyutu == 0) {
    return;
  }
  const size_t dolu = strlen(tampon);
  if (dolu + 1 >= tamponBoyutu) {
    return;
  }
  if (!ilkMi) {
    const char*  ayrac    = " | ";
    const size_t ayracUz  = strlen(ayrac);
    if (dolu + ayracUz + 1 < tamponBoyutu) {
      memcpy(tampon + dolu, ayrac, ayracUz);
      tampon[dolu + ayracUz] = '\0';
    } else {
      return;
    }
  }
  const size_t konum    = strlen(tampon);
  const size_t kalan    = tamponBoyutu - konum - 1;
  const size_t metinUz  = strlen(metin);
  const size_t kopyaUz  = (metinUz < kalan) ? metinUz : kalan;
  memcpy(tampon + konum, metin, kopyaUz);
  tampon[konum + kopyaUz] = '\0';
  ilkMi = false;
}

}  // namespace

SollamaKarari sollamaKarariHesapla(
    const YolDurumu& yol,
    const SistemAyarlari& ayar) {
  SollamaKarari karar{};
  uint16_t      maske = NEDEN_YOK;

  // --- Katman 1: Mobil / Seri Acil Durum Manuel Yasagi ---
  if (ayar.manuelYasakAktif) {
    maske |= NEDEN_MANUEL_ACIL_YASAK;
  }

  // --- Katman 2: Sollama Bolgesi Konvoy Doluluk Kontrolu (IR-2 / IR-3) ---
  if (yol.bolgedekiAracSayisi >= static_cast<int16_t>(ayar.maksKonvoyArac)) {
    maske |= NEDEN_KONVOY_DOLU;
  }

  // --- Katman 3: Efektif Ambulans Hizi, Ondeki Arac Farki ve Viraj Siniri ---
  float vAmbulans = (yol.mod == CalismaModu::AKTIF_AMBULANS && yol.ambulansHiziOlculdu)
                        ? yol.ambulansHiziCms
                        : ayar.nominalAmbulansHiziCms;
  if (vAmbulans < Ayarlar::MIN_GECERLI_HIZ_CMS) {
    vAmbulans = Ayarlar::MIN_GECERLI_HIZ_CMS;
  }
  karar.kullanilanAmbulansHizi = vAmbulans;

  float gerekenSollamaSn = 0.0f;
  if (yol.mod == CalismaModu::AKTIF_AMBULANS && yol.ondekiHizTaze) {
    const float hizFarki = vAmbulans - yol.ondekiAracHiziCms;
    if (hizFarki <= ayar.minHizFarkiCms) {
      maske |= NEDEN_HIZ_FARKI_YETERSIZ;
      // Diger katmanlari (viraj / TTC) de hesaplayabilmek icin sabit manevra suresi kullan
      gerekenSollamaSn = ayar.sabitManevraMesafesiCm / vAmbulans;
    } else {
      gerekenSollamaSn = ayar.goreceliSollamaMesafesiCm / hizFarki;
    }
  } else {
    gerekenSollamaSn = ayar.sabitManevraMesafesiCm / vAmbulans;
  }
  karar.gerekenSollamaSuresiSn = gerekenSollamaSn;

  const float bitisKonumYCm   = Ayarlar::SAG_KAPI_CIKIS_Y_CM + (vAmbulans * gerekenSollamaSn);
  karar.tahminiBitisKonumYCm  = bitisKonumYCm;
  if (bitisKonumYCm > Ayarlar::VIRAJ_BASLANGIC_Y_CM) {
    maske |= NEDEN_VIRAJ_MESAFESI_YETERSIZ;
  }

  // --- Katman 3b: Ambulans Viraj Yasak Bolgesinde mi? (Hibrit IR-3 + Y_A(t)) ---
  if (yol.virajYasakBolgesinde) {
    maske |= NEDEN_VIRAJ_MESAFESI_YETERSIZ;
  }

  // --- Katman 4: Karsi Serit ve TTC (Time-to-Collision) Kontrolu ---
  if (yol.karsiSerit == KarsiSeritDurumu::KAPIDA) {
    // IR-5 tetiklendi ama IR-4 henuz olculmedi -> Fail-Safe aninda KIRMIZI
    maske |= NEDEN_KARSI_ARAC_YAKLASIYOR;
  } else if (yol.karsiSerit == KarsiSeritDurumu::TAKIPTE) {
    const float mevcutMesafeCm = yol.karsiAracKonumYCm - Ayarlar::SAG_KAPI_CIKIS_Y_CM;
    const float yaklasmaHizi   = vAmbulans + yol.karsiAracHiziCms;

    karar.mevcutMesafeCm = mevcutMesafeCm;
    karar.ttcGecerli     = true;

    if (mevcutMesafeCm <= 0.0f || yaklasmaHizi <= 0.0f) {
      karar.ttcSn = 0.0f;
      maske |= NEDEN_KARSI_ARAC_TEHLIKESI;
    } else {
      karar.ttcSn = mevcutMesafeCm / yaklasmaHizi;
      const float gerekenGuvenliTtcSn = ayar.guvenlikKatsayisi * gerekenSollamaSn;
      if (karar.ttcSn < gerekenGuvenliTtcSn) {
        maske |= NEDEN_KARSI_ARAC_TEHLIKESI;
      }
    }
  }

  karar.retNedeniMaskesi = maske;
  karar.sollamaGuvenli   = (maske == NEDEN_YOK);
  return karar;
}

void retNedenleriniMetneCevir(uint16_t nedenMaskesi, char* ciktiTamponu, size_t tamponBoyutu) {
  if (ciktiTamponu == nullptr || tamponBoyutu == 0) {
    return;
  }
  ciktiTamponu[0] = '\0';

  if (nedenMaskesi == NEDEN_YOK) {
    const char*  yokMetni = "YOK";
    const size_t uzunluk  = strlen(yokMetni);
    const size_t kopya    = (uzunluk < tamponBoyutu - 1) ? uzunluk : (tamponBoyutu - 1);
    memcpy(ciktiTamponu, yokMetni, kopya);
    ciktiTamponu[kopya] = '\0';
    return;
  }

  bool ilkMi = true;
  if (nedenMaskesi & NEDEN_MANUEL_ACIL_YASAK)       nedenMetniEkle(ciktiTamponu, tamponBoyutu, "MANUEL_ACIL_YASAK", ilkMi);
  if (nedenMaskesi & NEDEN_KONVOY_DOLU)             nedenMetniEkle(ciktiTamponu, tamponBoyutu, "KONVOY_DOLU", ilkMi);
  if (nedenMaskesi & NEDEN_KARSI_ARAC_YAKLASIYOR)   nedenMetniEkle(ciktiTamponu, tamponBoyutu, "KARSI_ARAC_YAKLASIYOR", ilkMi);
  if (nedenMaskesi & NEDEN_KARSI_ARAC_TEHLIKESI)    nedenMetniEkle(ciktiTamponu, tamponBoyutu, "KARSI_ARAC_TEHLIKESI", ilkMi);
  if (nedenMaskesi & NEDEN_HIZ_FARKI_YETERSIZ)      nedenMetniEkle(ciktiTamponu, tamponBoyutu, "HIZ_FARKI_YETERSIZ", ilkMi);
  if (nedenMaskesi & NEDEN_VIRAJ_MESAFESI_YETERSIZ) nedenMetniEkle(ciktiTamponu, tamponBoyutu, "VIRAJ_MESAFESI_YETERSIZ", ilkMi);
}
