#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "veri_tipleri.h"

// =============================================================================
// RSU MQTT Yoneticisi (Dual Mod: broker.emqx.io 1883 / HiveMQ Cloud 8883 TLS)
// - Non-blocking Wi-Fi + MQTT baglanti yonetimi (sensor kesmelerini bloke etmez)
// - LWT (status = "offline" / "online", retained)
// - Kismi JSON cmd destegi (yalnizca gelen alanlari gunceller)
// - Retained decision, config, stats ve canli telemetry yayini
// =============================================================================

struct MqttGuncellemeSonucu {
  bool yeniBaglandi          = false;  // Baglanti yeni kurulduysa ilk senkron yayini yapilir
  bool ayarDegisti           = false;  // cmd ile herhangi bir ayar degisti
  bool sayacSifirlandi       = false;  // cmd ile resetCounter=true geldi
  bool istatistikSifirlandi  = false;  // cmd ile resetStats=true geldi
};

void mqttBaslat();

// Her loop() turunda cagrilir; Wi-Fi/MQTT baglantisini ve gelen cmd komutlarini yonetir.
void mqttGuncelle(uint32_t simdiMs, SistemAyarlari& ayar, MqttGuncellemeSonucu& sonuc);

bool mqttBagliMi();

// --- Yayin Fonksiyonlari ---
bool mqttKararYayinla(const SollamaKarari& karar);
bool mqttTelemetriYayinla(
    const YolDurumu& yol,
    const SistemAyarlari& ayar);
bool mqttAyarYayinla(const SistemAyarlari& ayar);
bool mqttIstatistikYayinla();
