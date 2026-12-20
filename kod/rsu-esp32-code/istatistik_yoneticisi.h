#pragma once

#include <stdint.h>

#include "veri_tipleri.h"

// =============================================================================
// Buyuk Veri ve Gunluk Trafik Istatistik Modulu (ESP32 NVS / Preferences)
// - Sag/sol serit arac sayilari, ortalama/maksimum hiz, onay/ret dagilimi
// - Elektrik kesilse de korunmasi icin flash dostu seyrek NVS kaydi
// =============================================================================

void istatistikBaslat();

void istatistikSagAracKaydet(float hizCms, bool hizOlculdu, bool ambulansMi);
void istatistikKarsiAracKaydet(float hizCms);
void istatistikKararKaydet(const SollamaKarari& karar);

// Her loop() turunda cagirilir; degisiklik varsa belli aralikla NVS'e kaydeder
void istatistikGuncelle(uint32_t simdiMs);

// Tum sayaclari sifirlar ve aninda NVS'e yazar
void istatistikSifirla();

GunlukIstatistik istatistikOku();
float            istatistikOrtalamaHizCmsAl();
