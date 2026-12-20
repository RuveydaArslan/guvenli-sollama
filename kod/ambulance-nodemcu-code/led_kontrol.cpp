#include "led_kontrol.h"

#include <Arduino.h>

#include "ayarlar.h"

namespace {

LedDurumu sAktifDurum     = LedDurumu::BAGLANIYOR;
bool      sKirpmaAcik     = true;
uint32_t  sSonKirpmaMs    = 0;

void cikislariUygula() {
  switch (sAktifDurum) {
    case LedDurumu::YESIL_GUVENLI:
      digitalWrite(Ayarlar::PIN_LED_YESIL, HIGH);
      digitalWrite(Ayarlar::PIN_LED_KIRMIZI, LOW);
      break;

    case LedDurumu::KIRMIZI_YASAK:
      digitalWrite(Ayarlar::PIN_LED_YESIL, LOW);
      digitalWrite(Ayarlar::PIN_LED_KIRMIZI, HIGH);
      break;

    case LedDurumu::BAGLANIYOR:
    default:
      digitalWrite(Ayarlar::PIN_LED_YESIL, LOW);
      digitalWrite(Ayarlar::PIN_LED_KIRMIZI, sKirpmaAcik ? HIGH : LOW);
      break;
  }
}

}  // namespace

void ledKontrolBaslat() {
  pinMode(Ayarlar::PIN_LED_YESIL, OUTPUT);
  pinMode(Ayarlar::PIN_LED_KIRMIZI, OUTPUT);

  // Acilista varsayilan fail-safe: Yesil kapali, Kirmizi acik (baglaniyor)
  sAktifDurum  = LedDurumu::BAGLANIYOR;
  sKirpmaAcik  = true;
  sSonKirpmaMs = millis();
  cikislariUygula();
}

void ledDurumuAyarla(LedDurumu yeniDurum) {
  if (sAktifDurum == yeniDurum) {
    return;
  }
  sAktifDurum = yeniDurum;
  if (yeniDurum == LedDurumu::BAGLANIYOR) {
    sKirpmaAcik  = true;
    sSonKirpmaMs = millis();
  }
  cikislariUygula();
}

void ledKontrolGuncelle(uint32_t simdiMs) {
  if (sAktifDurum != LedDurumu::BAGLANIYOR) {
    return;
  }
  if ((simdiMs - sSonKirpmaMs) >= Ayarlar::BAGLANIYOR_KIRPMA_MS) {
    sSonKirpmaMs = simdiMs;
    sKirpmaAcik  = !sKirpmaAcik;
    cikislariUygula();
  }
}

LedDurumu ledDurumuAl() {
  return sAktifDurum;
}
