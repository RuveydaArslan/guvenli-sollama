#pragma once

#include <stdbool.h>
#include <stdint.h>

// =============================================================================
// Ambulans (NodeMCU ESP8266) MQTT Istemcisi ve Fail-Safe Takip Modulu
// - <ONEK>/decision ve <ONEK>/status (LWT) kanallarina abone olur
// - RSU cevrimdisi ("offline") olursa veya 10 sn heartbeat kesilirse otomatik KIRMIZI
// =============================================================================

struct AmbulansDurumu {
  bool     baglantiHazir    = false;  // Wi-Fi + MQTT bagli mi?
  bool     rsuCevrimici     = false;  // status == "online" veya canli artan seq alindi mi?
  bool     kararTaze        = false;  // Son 10 sn icinde gecerli decision geldi mi?
  bool     sollamaIzinli    = false;  // Gelen allow degeri
  uint32_t sonKararSiraNo   = 0;
  char     ilkRetNedeni[40] = {0};    // Seri Monitor logu icin
};

void ambulansMqttBaslat();
void ambulansMqttGuncelle(uint32_t simdiMs);
AmbulansDurumu ambulansDurumuAl(uint32_t simdiMs);
