#pragma once

#include <stdint.h>

// =============================================================================
// Ambulans Yesil / Kirmizi LED Kontrol Modulu (D1 / D2)
// - BAGLANIYOR    : Kirmizi LED yanip soner (Wi-Fi / MQTT yok -> Fail-Safe)
// - KIRMIZI_YASAK : Kirmizi LED sabit yanar (Yasak / RSU cevrimdisi / Timeout)
// - YESIL_GUVENLI : Yesil LED sabit yanar (Yalnizca taze ve guvenli kararda)
// =============================================================================

enum class LedDurumu : uint8_t {
  BAGLANIYOR    = 0,
  KIRMIZI_YASAK = 1,
  YESIL_GUVENLI = 2,
};

void ledKontrolBaslat();
void ledDurumuAyarla(LedDurumu yeniDurum);
void ledKontrolGuncelle(uint32_t simdiMs);
LedDurumu ledDurumuAl();
