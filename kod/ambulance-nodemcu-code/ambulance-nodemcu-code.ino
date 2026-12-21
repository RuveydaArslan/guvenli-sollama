// =============================================================================
// Akilli Sollama Sistemi (V2I) - Ambulans Arac Ici Birimi
// Hedef Kart : NodeMCU ESP8266 (Arduino IDE -> NodeMCU 1.0 ESP-12E Module)
// Pinler     : D1 (GPIO 5) = Yesil LED | D2 (GPIO 4) = Kirmizi LED
// Guvenlik   : Acilista, baglanti kopmasinda, RSU offline veya 10 sn heartbeat
//              kesintisinde otomatik KIRMIZI LED (Fail-Safe)
// =============================================================================

#include <Arduino.h>
#include <string.h>

#include "ayarlar.h"
#include "led_kontrol.h"
#include "mqtt_istemci.h"

namespace {

enum class EkranDurumu : uint8_t {
  ILK_ACILIS = 0,
  BAGLANIYOR,
  RSU_CEVRIMDISI,
  HEARTBEAT_KOPTU,
  KIRMIZI_YASAK,
  YESIL_GUVENLI,
};

EkranDurumu gOncekiEkranDurumu = EkranDurumu::ILK_ACILIS;
char        gOncekiNeden[40]   = {0};

}  // namespace

void setup() {
  Serial.begin(Ayarlar::SERI_PORT_HIZI);
  delay(200);

  // 1) Ilk is LED'leri Fail-Safe (Kirmizi) olarak baslat
  ledKontrolBaslat();

  Serial.println();
  Serial.println(F("=== AMBULANS NODEMCU HAZIR (D1=Yesil, D2=Kirmizi) ==="));

  // 2) Wi-Fi ve MQTT istemcisini non-blocking baslat
  ambulansMqttBaslat();
}

void loop() {
  const uint32_t simdiMs = millis();

  // 1) Wi-Fi / MQTT baglantisini ve gelen RSU kararlarini isle
  ambulansMqttGuncelle(simdiMs);

  // 2) Fail-Safe karar degerlendirmesi
  const AmbulansDurumu durum = ambulansDurumuAl(simdiMs);

  LedDurumu   hedefLed    = LedDurumu::KIRMIZI_YASAK;
  EkranDurumu ekranDurumu = EkranDurumu::KIRMIZI_YASAK;

  if (!durum.baglantiHazir) {
    hedefLed    = LedDurumu::BAGLANIYOR;
    ekranDurumu = EkranDurumu::BAGLANIYOR;
  } else if (!durum.rsuCevrimici) {
    hedefLed    = LedDurumu::KIRMIZI_YASAK;
    ekranDurumu = EkranDurumu::RSU_CEVRIMDISI;
  } else if (!durum.kararTaze) {
    hedefLed    = LedDurumu::KIRMIZI_YASAK;
    ekranDurumu = EkranDurumu::HEARTBEAT_KOPTU;
  } else if (durum.sollamaIzinli) {
    hedefLed    = LedDurumu::YESIL_GUVENLI;
    ekranDurumu = EkranDurumu::YESIL_GUVENLI;
  } else {
    hedefLed    = LedDurumu::KIRMIZI_YASAK;
    ekranDurumu = EkranDurumu::KIRMIZI_YASAK;
  }

  // 3) LED cikisini guncelle
  ledDurumuAyarla(hedefLed);
  ledKontrolGuncelle(simdiMs);

  // 4) Yalnizca durum veya ret nedeni degistiginde tek satir temiz log bas
  const bool nedenDegisti =
      (ekranDurumu == EkranDurumu::KIRMIZI_YASAK) &&
      (strcmp(gOncekiNeden, durum.ilkRetNedeni) != 0);

  if (ekranDurumu != gOncekiEkranDurumu || nedenDegisti) {
    switch (ekranDurumu) {
      case EkranDurumu::BAGLANIYOR:
        Serial.println(F("[LED] KIRMIZI (yanip sonuyor) -> Wi-Fi / MQTT baglaniyor"));
        break;
      case EkranDurumu::RSU_CEVRIMDISI:
        Serial.println(F("[LED] KIRMIZI (sabit) -> RSU cevrimdisi (FAIL-SAFE)"));
        break;
      case EkranDurumu::HEARTBEAT_KOPTU:
        Serial.println(F("[LED] KIRMIZI (sabit) -> RSU heartbeat zaman asimi (FAIL-SAFE)"));
        break;
      case EkranDurumu::YESIL_GUVENLI:
        Serial.println(F("[LED] YESIL   (sabit) -> SOLLAMA GUVENLI"));
        break;
      case EkranDurumu::KIRMIZI_YASAK:
        Serial.printf("[LED] KIRMIZI (sabit) -> SOLLAMA YASAK (%s)\n", durum.ilkRetNedeni);
        break;
      default:
        break;
    }

    gOncekiEkranDurumu = ekranDurumu;
    strncpy(gOncekiNeden, durum.ilkRetNedeni, sizeof(gOncekiNeden) - 1);
    gOncekiNeden[sizeof(gOncekiNeden) - 1] = '\0';
  }
}
