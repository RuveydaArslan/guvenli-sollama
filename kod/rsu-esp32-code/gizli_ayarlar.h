#pragma once

// =============================================================================
// RSU (ESP32) Wi-Fi ve MQTT Baglanti Ayarlari
// =============================================================================
// GEREKLI ARDUINO IDE KUTUPHANELERI (Library Manager'dan kurun):
//   1) PubSubClient   (Nick O'Leary)
//   2) ArduinoJson    (Benoit Blanchon - v7.x)
// =============================================================================

// --- 1) Wi-Fi Bilgileri (Kendi aginizla degistirin) ---
#define WIFI_SSID               ""
#define WIFI_SIFRE              ""

// --- 2) MQTT Broker Modu Secimi ---
// false -> Gelistirme modu: broker.emqx.io (Port 1883, sifresiz, App Inventor ile hizli test)
// true  -> Sunum modu     : HiveMQ Cloud   (Port 8883, TLS, kullanici adi + sifre)
#define MQTT_TLS_KULLAN         false

// Gelistirme (Sifresiz TCP - Port 1883)
#define MQTT_SUNUCU_ACIK        "broker.emqx.io"
#define MQTT_PORT_ACIK          1883

// Sunum (HiveMQ Cloud TLS - Port 8883)
// Not: HiveMQ panelinde RSU, Ambulans ve Mobil Uygulama icin ayri kullanicilar acmaniz onerilir.
#define MQTT_SUNUCU_TLS         ""
#define MQTT_PORT_TLS           8883
#define MQTT_KULLANICI          ""
#define MQTT_SIFRE              ""

// --- 3) Benzersiz Topic Oneki ---
// Tum cihazlar (RSU, NodeMCU Ambulans ve MIT App Inventor) bu onekle ayni kanallari kullanir:
//   <ONEK>/decision   (retained)
//   <ONEK>/telemetry
//   <ONEK>/stats      (retained)
//   <ONEK>/config     (retained)
//   <ONEK>/status     (LWT, retained)
//   <ONEK>/cmd        (App -> RSU kismi JSON komutlari)
#define MQTT_TOPIC_ONEK         ""
