#include "istatistik_yoneticisi.h"

#include <Preferences.h>

#include "ayarlar.h"

namespace {

constexpr const char* kNvsAlani = "v2i_ist";

Preferences      sNvs;
GunlukIstatistik sIstatistik{};
bool             sDegisiklikVar = false;
uint32_t         sSonKayitMs    = 0;

void nvsDenYukle() {
  if (!sNvs.begin(kNvsAlani, false)) {
    return;
  }
  sIstatistik.sagSeritAracSayisi   = sNvs.getUInt("sag", 0);
  sIstatistik.karsiSeritAracSayisi = sNvs.getUInt("karsi", 0);
  sIstatistik.ambulansGecisSayisi  = sNvs.getUInt("amb", 0);
  sIstatistik.yesilKararSayisi     = sNvs.getUInt("yesil", 0);
  sIstatistik.kirmiziKararSayisi   = sNvs.getUInt("kirm", 0);
  sIstatistik.retManuelSayisi      = sNvs.getUInt("r_man", 0);
  sIstatistik.retKonvoySayisi      = sNvs.getUInt("r_kon", 0);
  sIstatistik.retKarsiAracSayisi   = sNvs.getUInt("r_kar", 0);
  sIstatistik.retHizFarkiSayisi    = sNvs.getUInt("r_hiz", 0);
  sIstatistik.retVirajSayisi       = sNvs.getUInt("r_vir", 0);
  sIstatistik.hizToplamiCms        = sNvs.getFloat("h_top", 0.0f);
  sIstatistik.hizOrnekSayisi       = sNvs.getUInt("h_say", 0);
  sIstatistik.maksimumHizCms       = sNvs.getFloat("h_mak", 0.0f);
  sNvs.end();
}

void nvsYeKaydet() {
  if (!sNvs.begin(kNvsAlani, false)) {
    return;
  }
  sNvs.putUInt("sag", sIstatistik.sagSeritAracSayisi);
  sNvs.putUInt("karsi", sIstatistik.karsiSeritAracSayisi);
  sNvs.putUInt("amb", sIstatistik.ambulansGecisSayisi);
  sNvs.putUInt("yesil", sIstatistik.yesilKararSayisi);
  sNvs.putUInt("kirm", sIstatistik.kirmiziKararSayisi);
  sNvs.putUInt("r_man", sIstatistik.retManuelSayisi);
  sNvs.putUInt("r_kon", sIstatistik.retKonvoySayisi);
  sNvs.putUInt("r_kar", sIstatistik.retKarsiAracSayisi);
  sNvs.putUInt("r_hiz", sIstatistik.retHizFarkiSayisi);
  sNvs.putUInt("r_vir", sIstatistik.retVirajSayisi);
  sNvs.putFloat("h_top", sIstatistik.hizToplamiCms);
  sNvs.putUInt("h_say", sIstatistik.hizOrnekSayisi);
  sNvs.putFloat("h_mak", sIstatistik.maksimumHizCms);
  sNvs.end();
  sDegisiklikVar = false;
}

void hizOrnegiEkle(float hizCms) {
  if (hizCms <= 0.0f) {
    return;
  }
  sIstatistik.hizToplamiCms += hizCms;
  ++sIstatistik.hizOrnekSayisi;
  if (hizCms > sIstatistik.maksimumHizCms) {
    sIstatistik.maksimumHizCms = hizCms;
  }
}

}  // namespace

void istatistikBaslat() {
  sIstatistik    = GunlukIstatistik{};
  sDegisiklikVar = false;
  sSonKayitMs    = 0;
  nvsDenYukle();
}

void istatistikSagAracKaydet(float hizCms, bool hizOlculdu, bool ambulansMi) {
  ++sIstatistik.sagSeritAracSayisi;
  if (ambulansMi) {
    ++sIstatistik.ambulansGecisSayisi;
  }
  if (hizOlculdu) {
    hizOrnegiEkle(hizCms);
  }
  sDegisiklikVar = true;
}

void istatistikKarsiAracKaydet(float hizCms) {
  ++sIstatistik.karsiSeritAracSayisi;
  hizOrnegiEkle(hizCms);
  sDegisiklikVar = true;
}

void istatistikKararKaydet(const SollamaKarari& karar) {
  if (karar.sollamaGuvenli) {
    ++sIstatistik.yesilKararSayisi;
  } else {
    ++sIstatistik.kirmiziKararSayisi;
    if (karar.retNedeniMaskesi & NEDEN_MANUEL_ACIL_YASAK) ++sIstatistik.retManuelSayisi;
    if (karar.retNedeniMaskesi & NEDEN_KONVOY_DOLU) ++sIstatistik.retKonvoySayisi;
    if (karar.retNedeniMaskesi & (NEDEN_KARSI_ARAC_YAKLASIYOR | NEDEN_KARSI_ARAC_TEHLIKESI)) {
      ++sIstatistik.retKarsiAracSayisi;
    }
    if (karar.retNedeniMaskesi & NEDEN_HIZ_FARKI_YETERSIZ) ++sIstatistik.retHizFarkiSayisi;
    if (karar.retNedeniMaskesi & NEDEN_VIRAJ_MESAFESI_YETERSIZ) ++sIstatistik.retVirajSayisi;
  }
  sDegisiklikVar = true;
}

void istatistikGuncelle(uint32_t simdiMs) {
  if (sDegisiklikVar && (simdiMs - sSonKayitMs) >= Ayarlar::ISTATISTIK_KAYIT_ARALIGI_MS) {
    nvsYeKaydet();
    sSonKayitMs = simdiMs;
  }
}

void istatistikSifirla() {
  sIstatistik = GunlukIstatistik{};
  nvsYeKaydet();
}

GunlukIstatistik istatistikOku() {
  return sIstatistik;
}

float istatistikOrtalamaHizCmsAl() {
  if (sIstatistik.hizOrnekSayisi == 0) {
    return 0.0f;
  }
  return sIstatistik.hizToplamiCms / static_cast<float>(sIstatistik.hizOrnekSayisi);
}
