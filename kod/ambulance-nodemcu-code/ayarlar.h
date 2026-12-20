#pragma once

#include <stdint.h>

// =============================================================================
// Ambulans (NodeMCU ESP8266) Donanim ve Fail-Safe Sabitleri
// Referans: maket_kordinatlari_ve_pin_semasi.md
// =============================================================================

namespace Ayarlar {

// --- Pin Haritasi (GPIO Numaralari) ---
constexpr uint8_t  PIN_LED_YESIL            = 5;       // D1 (GPIO 5) -> 220 Ohm -> Yesil LED (+)
constexpr uint8_t  PIN_LED_KIRMIZI          = 4;       // D2 (GPIO 4) -> 220 Ohm -> Kirmizi LED (+)

// --- Fail-Safe ve Zamanlama Sabitleri ---
constexpr uint32_t SERI_PORT_HIZI           = 115200UL;
constexpr uint32_t HEARTBEAT_ZAMAN_ASIMI_MS = 10000UL; // 10 sn taze karar gelmezse otomatik KIRMIZI
constexpr uint32_t MQTT_YENIDEN_BAGLANMA_MS = 5000UL;  // Non-blocking yeniden baglanma araligi
constexpr uint32_t BAGLANIYOR_KIRPMA_MS     = 400UL;   // Baglanti yokken Kirmizi LED yanip sonme suresi
constexpr uint16_t MQTT_KEEPALIVE_SN        = 20U;     // Hotspot/public broker dalgalanmalarina dayanikli keepalive
constexpr uint16_t MQTT_TAMPON_BOYUTU       = 512U;

}  // namespace Ayarlar
