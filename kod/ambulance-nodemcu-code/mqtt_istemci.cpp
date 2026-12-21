#include "mqtt_istemci.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <string.h>

#include "ayarlar.h"
#include "gizli_ayarlar.h"

#if MQTT_TLS_KULLAN
#include <WiFiClientSecure.h>
#else
#include <WiFiClient.h>
#endif

namespace {

constexpr const char* kTopicDecision = MQTT_TOPIC_ONEK "/decision";
constexpr const char* kTopicStatus   = MQTT_TOPIC_ONEK "/status";

#if MQTT_TLS_KULLAN
WiFiClientSecure sAgIstemci;
constexpr const char* kMqttSunucu = MQTT_SUNUCU_TLS;
constexpr uint16_t    kMqttPort   = MQTT_PORT_TLS;
#else
WiFiClient sAgIstemci;
constexpr const char* kMqttSunucu = MQTT_SUNUCU_ACIK;
constexpr uint16_t    kMqttPort   = MQTT_PORT_ACIK;
#endif

PubSubClient sMqtt(sAgIstemci);

bool     sWifiBagliydi     = false;
bool     sMqttBagliydi     = false;
uint32_t sSonWifiDenemeMs  = 0;
uint32_t sSonMqttDenemeMs  = 0;
char     sIstemciId[32]    = {0};

bool     sRsuCevrimici     = false;
bool     sKararAlindi      = false;
bool     sSollamaIzinli    = false;
uint32_t sSonKararZamaniMs = 0;
uint32_t sSonKararSiraNo   = 0;
char     sIlkRetNedeni[40] = "YOK";

void durumMesajiniIsle(const char* metin) {
  if (strcmp(metin, "online") == 0) {
    if (!sRsuCevrimici) {
      Serial.println(F("[RSU] Cevrimici (online)"));
    }
    sRsuCevrimici = true;
  } else {
    if (sRsuCevrimici) {
      Serial.println(F("[RSU] Cevrimdisi (offline) -> FAIL-SAFE KIRMIZI"));
    }
    sRsuCevrimici  = false;
    sSollamaIzinli = false;
  }
}

void kararMesajiniIsle(const char* jsonMetni, uint32_t simdiMs) {
  JsonDocument doc;
  const DeserializationError hata = deserializeJson(doc, jsonMetni);
  if (hata || doc["allow"].isNull()) {
    // Bozuk JSON gelirse fail-safe olarak yasak kabul et
    sSollamaIzinli = false;
    strncpy(sIlkRetNedeni, "GECERSIZ_VERI", sizeof(sIlkRetNedeni) - 1);
    sIlkRetNedeni[sizeof(sIlkRetNedeni) - 1] = '\0';
    return;
  }

  const bool oncekiKararVardi = sKararAlindi;
  bool       canliSeqArtti    = false;

  if (!doc["seq"].isNull()) {
    const uint32_t yeniSeq = doc["seq"].as<uint32_t>();
    if (oncekiKararVardi && yeniSeq != sSonKararSiraNo) {
      canliSeqArtti = true;
    }
    sSonKararSiraNo = yeniSeq;
  }

  // Olen RSU'nun tek seferlik retained mesaji seq arttirmaz (yanlis YESIL riski sifir).
  // Ancak canli RSU'nun artan seq heartbeat'i gelirse sahte offline kilitlenmesi otomatik cozulur.
  if (canliSeqArtti && !sRsuCevrimici) {
    sRsuCevrimici = true;
    Serial.println(F("[RSU] Canli heartbeat (artan seq) algilandi -> cevrimici"));
  }

  sSollamaIzinli    = doc["allow"].as<bool>();
  sSonKararZamaniMs = simdiMs;
  sKararAlindi      = true;

  if (sSollamaIzinli) {
    strncpy(sIlkRetNedeni, "YOK", sizeof(sIlkRetNedeni) - 1);
  } else if (doc["reasons"].is<JsonArrayConst>() && doc["reasons"].as<JsonArrayConst>().size() > 0) {
    const char* ilkNeden = doc["reasons"][0].as<const char*>();
    strncpy(sIlkRetNedeni, (ilkNeden != nullptr) ? ilkNeden : "YASAK", sizeof(sIlkRetNedeni) - 1);
  } else {
    strncpy(sIlkRetNedeni, "YASAK", sizeof(sIlkRetNedeni) - 1);
  }
  sIlkRetNedeni[sizeof(sIlkRetNedeni) - 1] = '\0';
}

void mqttMesajCallback(char* topic, byte* payload, unsigned int length) {
  if (length == 0 || length >= 384) {
    return;
  }

  char tampon[384];
  memcpy(tampon, payload, length);
  tampon[length] = '\0';

  if (strcmp(topic, kTopicStatus) == 0) {
    durumMesajiniIsle(tampon);
  } else if (strcmp(topic, kTopicDecision) == 0) {
    kararMesajiniIsle(tampon, millis());
  }
}

bool brokerBaglan() {
#if MQTT_TLS_KULLAN
  const bool baglandi = sMqtt.connect(sIstemciId, MQTT_KULLANICI, MQTT_SIFRE);
#else
  const bool baglandi = sMqtt.connect(sIstemciId);
#endif

  if (baglandi) {
    // Once status, sonra decision abone ol -> eski retained karar RSU offline ise YESIL yakamaz
    sRsuCevrimici   = false;
    sKararAlindi    = false;
    sSollamaIzinli  = false;
    sSonKararSiraNo = 0;
    sMqtt.subscribe(kTopicStatus);
    sMqtt.subscribe(kTopicDecision);
    Serial.printf("[MQTT] Baglandi -> %s:%u (%s)\n",
                  kMqttSunucu, kMqttPort, MQTT_TLS_KULLAN ? "TLS" : "TCP");
  } else {
    Serial.printf("[MQTT] Baglanti basarisiz (rc=%d), 5 sn sonra tekrar denenecek\n", sMqtt.state());
  }
  return baglandi;
}

}  // namespace

void ambulansMqttBaslat() {
  snprintf(sIstemciId, sizeof(sIstemciId), "v2i-amb-%06X",
           static_cast<unsigned int>(ESP.getChipId() & 0xFFFFFFU));

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_SIFRE);
  sSonWifiDenemeMs = millis();

#if MQTT_TLS_KULLAN
  sAgIstemci.setInsecure();
#endif

  sMqtt.setServer(kMqttSunucu, kMqttPort);
  sMqtt.setCallback(mqttMesajCallback);
  sMqtt.setBufferSize(Ayarlar::MQTT_TAMPON_BOYUTU);
  sMqtt.setKeepAlive(Ayarlar::MQTT_KEEPALIVE_SN);

  Serial.printf("[MQTT] Wi-Fi baslatildi (%s) | Onek: %s\n", WIFI_SSID, MQTT_TOPIC_ONEK);
}

void ambulansMqttGuncelle(uint32_t simdiMs) {
  // 1) Wi-Fi takibi (non-blocking)
  const wl_status_t wifiDurum = WiFi.status();
  const bool        wifiBagli = (wifiDurum == WL_CONNECTED);
  if (wifiBagli && !sWifiBagliydi) {
    sWifiBagliydi = true;
    Serial.printf("[WIFI] Baglandi | IP: %s\n", WiFi.localIP().toString().c_str());
    sSonMqttDenemeMs = simdiMs - Ayarlar::MQTT_YENIDEN_BAGLANMA_MS;
  } else if (!wifiBagli) {
    if (sWifiBagliydi) {
      sWifiBagliydi    = false;
      sMqttBagliydi    = false;
      sRsuCevrimici    = false;
      sSollamaIzinli   = false;
      sSonWifiDenemeMs = simdiMs;
      Serial.println(F("[WIFI] Baglanti koptu -> FAIL-SAFE KIRMIZI"));
    }
    if ((simdiMs - sSonWifiDenemeMs) >= 15000UL) {
      sSonWifiDenemeMs = simdiMs;
      if (wifiDurum == WL_NO_SSID_AVAIL) {
        Serial.println(F("[WIFI] Ag bulunamadi! (Hotspot 2.4 GHz ve SSID adini kontrol edin)"));
      } else {
        Serial.printf("[WIFI] Hala baglanamadi (durum=%d), tekrar deneniyor...\n", static_cast<int>(wifiDurum));
      }
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_SIFRE);
    }
    return;
  }

  // 2) MQTT takibi (non-blocking)
  if (!sMqtt.connected()) {
    if (sMqttBagliydi) {
      sMqttBagliydi  = false;
      sRsuCevrimici  = false;
      sSollamaIzinli = false;
      Serial.println(F("[MQTT] Broker baglantisi koptu -> FAIL-SAFE KIRMIZI"));
    }
    if ((simdiMs - sSonMqttDenemeMs) >= Ayarlar::MQTT_YENIDEN_BAGLANMA_MS) {
      sSonMqttDenemeMs = simdiMs;
      if (brokerBaglan()) {
        sMqttBagliydi = true;
      }
    }
    return;
  }

  // 3) Gelen MQTT mesajlarini isle
  sMqtt.loop();
}

AmbulansDurumu ambulansDurumuAl(uint32_t simdiMs) {
  AmbulansDurumu durum{};
  durum.baglantiHazir  = (WiFi.status() == WL_CONNECTED) && sMqtt.connected();
  durum.rsuCevrimici   = sRsuCevrimici;
  durum.kararTaze      = sKararAlindi && ((simdiMs - sSonKararZamaniMs) < Ayarlar::HEARTBEAT_ZAMAN_ASIMI_MS);
  durum.sollamaIzinli  = sSollamaIzinli;
  durum.sonKararSiraNo = sSonKararSiraNo;
  strncpy(durum.ilkRetNedeni, sIlkRetNedeni, sizeof(durum.ilkRetNedeni) - 1);
  durum.ilkRetNedeni[sizeof(durum.ilkRetNedeni) - 1] = '\0';
  return durum;
}
