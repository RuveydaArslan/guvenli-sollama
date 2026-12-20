#pragma once

#include <stdint.h>

#include "veri_tipleri.h"

// =============================================================================
// Seri Monitor Arayuzu — Olay Odakli, Kisa ve Okunakli Loglama (115200 baud)
// - Varsayilan mod: Sessiz / olay odakli (bos dururken gereksiz satir basmaz)
// - 'detay ac' ile IR-1 ve kinematik ara degerler gorulebilir
// =============================================================================

struct SeriKomutSonucu {
  bool durumIstendi          = false;
  bool yolDegisti            = false;  // 'sifirla' veya 'sim ...' sonrasi anlik telemetri yayini icin
  bool istatistikSifirlandi  = false;  // 'istatistik sifirla' sonrasi anlik stats yayini icin
};

void seriBaslangicYazdir(const SistemAyarlari& ayar);
void seriYardimYazdir();

// Non-blocking komut okuyucu
SeriKomutSonucu seriKomutlariGuncelle(
    uint32_t simdiMs,
    SistemAyarlari& ayar,
    bool& otomatikYazdir,
    bool& detayLog);

void seriKapiOlaylariniYazdir(
    const KapiOlaylari& olaylar,
    int16_t bolgedekiAracSayisi,
    uint8_t maksKonvoyArac,
    bool detayLog);

void seriKararDegisiminiYazdir(
    const SollamaKarari& karar,
    const YolDurumu& yol,
    const SistemAyarlari& ayar,
    bool detayLog);

void seriDurumYazdir(
    const SollamaKarari& karar,
    const YolDurumu& yol,
    const SistemAyarlari& ayar);

void seriIstatistikYazdir();
