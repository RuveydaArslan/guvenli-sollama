#pragma once

#include <stdint.h>

#include "veri_tipleri.h"

// =============================================================================
// IR-1..IR-5 ve Hall (HW-477) Sensor Kapilari Modulu
// - Donanim kesmesi (FALLING) ile mikrosaniye hassasiyetli hiz olcumu
// - Oyuncak araclarda tekerlek/cam boslugu cift sayim korumasi (debounce)
// - Hall (17 cm) -> IR-1 (20 cm) -> IR-2 (30 cm) ambulans kimlik aktarimi
// - IR-2 (+1) / IR-3 (-1) sollama bolgesi konvoy sayaci
// - IR-5 -> IR-4 karsi serit hiz olcumu ve sabit hizli canli Y_B(t) takibi
// =============================================================================

void sensorKapilariBaslat();

// Her loop() turunda cagrilir; kesmeleri isler, debounce ve zaman asimlarini yonetir
void sensorKapilariGuncelle(uint32_t simdiMs, KapiOlaylari& olaylar);

// Karar motoruna verilecek guncel yol ozetini dondurur
YolDurumu sensorKapilariYolDurumuAl(uint32_t simdiMs);

// Konvoy sayacini manuel olarak 0'a ceker (Seri Monitor ve ileride mobil uygulama)
void sensorKapilariSayaciSifirla();

// --- Seri Monitor Test ve Simulasyon Yardimcilari ---
void sensorKapilariSayacAyarla(int16_t yeniSayi);
void sensorKapilariOndekiAracSimuleEt(float hizCms, uint32_t simdiMs);
void sensorKapilariAmbulansSimuleEt(float hizCms, uint32_t simdiMs);
void sensorKapilariKarsiAracSimuleEt(float hizCms, uint32_t simdiMs);
void sensorKapilariHepsiniTemizle();
