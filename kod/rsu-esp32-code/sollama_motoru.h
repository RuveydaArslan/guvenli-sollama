#pragma once

#include <stddef.h>
#include <stdint.h>

#include "veri_tipleri.h"

// =============================================================================
// Saf Sollama Karar Motoru (Hibrit Kinematik + TTC)
// - Donanim pinlerinden tamamen bagimsizdir (yalnizca veri alir, karar doner)
// - 4 katmanli guvenlik kontrolu + coklu ret nedeni bitmask'i uretir
// =============================================================================

SollamaKarari sollamaKarariHesapla(
    const YolDurumu& yol,
    const SistemAyarlari& ayar);

// Ret nedeni bitmask'ini okunabilir metne cevirir (or. "KONVOY_DOLU | KARSI_ARAC_TEHLIKESI").
// Yasak yoksa "YOK" yazar.
void retNedenleriniMetneCevir(uint16_t nedenMaskesi, char* ciktiTamponu, size_t tamponBoyutu);

// Maket hizini (cm/s) 1:32 olcekli gercek yol hizina (km/h) cevirir.
inline float hizCmsToGercekKmh(float hizCms) {
  return hizCms * Ayarlar::CMS_DEN_KMH_CARPANI;
}
