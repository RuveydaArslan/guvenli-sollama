#include "mqtt_yoneticisi.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <math.h>
#include <string.h>

#include "ayarlar.h"
#include "gizli_ayarlar.h"
#include "istatistik_yoneticisi.h"
#include "sensor_kapilari.h"
#include "sollama_motoru.h"

#if MQTT_TLS_KULLAN
#include <WiFiClientSecure.h>
#else
#include <WiFiClient.h>
#endif

namespace {

// --- Tam Topic Yollari ---
constexpr const char* kTopicDecision  = MQTT_TOPIC_ONEK "/decision";
constexpr const char* kTopicTelemetry = MQTT_TOPIC_ONEK "/telemetry";
constexpr const char* kTopicStats     = MQTT_TOPIC_ONEK "/stats";
constexpr const char* kTopicConfig    = MQTT_TOPIC_ONEK "/config";
constexpr const char* kTopicStatus    = MQTT_TOPIC_ONEK "/status";
constexpr const char* kTopicCmd       = MQTT_TOPIC_ONEK "/cmd";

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

bool     sWifiBagliydi          = false;
bool     sMqttBagliydi          = false;
uint8_t  sSonWifiHataKodu       = 0;
uint32_t sSonWifiDenemeMs       = 0;
uint32_t sSonMqttDenemeMs       = 0;
uint32_t sKararSiraNo           = 0;
char     sIstemciId[32]         = {0};

void wifiOlayCallback(WiFiEvent_t olay, WiFiEventInfo_t bilgi) {
  if (olay == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    sSonWifiHataKodu = bilgi.wifi_sta_disconnected.reason;
  }
}

// Callback icinden dogrudan publish yapmamak icin gelen komut ve status ara degiskenleri
constexpr size_t kKomutTamponBoyutu = 384;
char   sGelenKomut[kKomutTamponBoyutu];
bool   sGelenKomutVar        = false;
bool   sDurumTekrarYayinla   = false;

inline float yuvarla1(float deger) {
  return roundf(deger * 10.0f) / 10.0f;
}

inline float yuvarla2(float deger) {
  return roundf(deger * 100.0f) / 100.0f;
}

bool boolAlaniOku(JsonVariantConst alan, bool& sonuc) {
  if (alan.is<bool>()) {
    sonuc = alan.as<bool>();
    return true;
  }
  if (alan.is<int>()) {
    sonuc = (alan.as<int>() != 0);
    return true;
  }
  if (alan.is<const char*>()) {
    const char* metin = alan.as<const char*>();
    if (strcmp(metin, "true") == 0 || strcmp(metin, "1") == 0) {
      sonuc = true;
      return true;
    }
    if (strcmp(metin, "false") == 0 || strcmp(metin, "0") == 0) {
      sonuc = false;
      return true;
    }
  }
  return false;
}

void mqttMesajCallback(char* topic, byte* payload, unsigned int length) {
  // RSU canliyken eski soket LWT'sinden veya disaridan "offline" duserse kendini duzeltmek icin isaretle
  if (strcmp(topic, kTopicStatus) == 0) {
    const bool onlineMi = (length == 6) && (memcmp(payload, "online", 6) == 0);
    if (!onlineMi) {
      sDurumTekrarYayinla = true;
    }
    return;
  }

  if (strcmp(topic, kTopicCmd) != 0) {
    return;
  }
  if (length == 0 || length >= kKomutTamponBoyutu) {
    return;
  }
  memcpy(sGelenKomut, payload, length);
  sGelenKomut[length] = '\0';
  sGelenKomutVar      = true;
}

void gelenKomutuIsle(SistemAyarlari& ayar, MqttGuncellemeSonucu& sonuc) {
  sGelenKomutVar = false;

  JsonDocument doc;
  const DeserializationError hata = deserializeJson(doc, sGelenKomut);
  if (hata) {
    Serial.printf("[MQTT-CMD] Gecersiz JSON: %s\n", hata.c_str());
    return;
  }

  // Kismi komut destegi: yalnizca JSON icinde gelen alanlar guncellenir
  if (!doc["manualBlock"].isNull()) {
    bool yeniDeger = false;
    if (boolAlaniOku(doc["manualBlock"], yeniDeger)) {
      ayar.manuelYasakAktif = yeniDeger;
      sonuc.ayarDegisti     = true;
      Serial.printf("[MQTT-CMD] manualBlock = %s\n", yeniDeger ? "true" : "false");
    }
  }

  if (!doc["safetyFactor"].isNull()) {
    const float yeniK = doc["safetyFactor"].as<float>();
    if (yeniK >= 0.5f && yeniK <= 5.0f) {
      ayar.guvenlikKatsayisi = yeniK;
      sonuc.ayarDegisti      = true;
      Serial.printf("[MQTT-CMD] safetyFactor = %.2f\n", yeniK);
    }
  }

  if (!doc["maxZoneVehicles"].isNull()) {
    const int yeniMaks = doc["maxZoneVehicles"].as<int>();
    if (yeniMaks >= 1 && yeniMaks <= 10) {
      ayar.maksKonvoyArac = static_cast<uint8_t>(yeniMaks);
      sonuc.ayarDegisti   = true;
      Serial.printf("[MQTT-CMD] maxZoneVehicles = %u\n", ayar.maksKonvoyArac);
    }
  }

  if (!doc["resetCounter"].isNull()) {
    bool sifirla = false;
    if (boolAlaniOku(doc["resetCounter"], sifirla) && sifirla) {
      sensorKapilariSayaciSifirla();
      sonuc.sayacSifirlandi = true;
      Serial.println(F("[MQTT-CMD] Konvoy sayaci sifirlandi"));
    }
  }

  if (!doc["resetStats"].isNull()) {
    bool sifirla = false;
    if (boolAlaniOku(doc["resetStats"], sifirla) && sifirla) {
      istatistikSifirla();
      sonuc.istatistikSifirlandi = true;
      Serial.println(F("[MQTT-CMD] Istatistikler sifirlandi"));
    }
  }
}

void nedenDizisiniDoldur(uint16_t maske, JsonArray dizi) {
  if (maske & NEDEN_MANUEL_ACIL_YASAK)       dizi.add("MANUEL_ACIL_YASAK");
  if (maske & NEDEN_KONVOY_DOLU)             dizi.add("KONVOY_DOLU");
  if (maske & NEDEN_KARSI_ARAC_YAKLASIYOR)   dizi.add("KARSI_ARAC_YAKLASIYOR");
  if (maske & NEDEN_KARSI_ARAC_TEHLIKESI)    dizi.add("KARSI_ARAC_TEHLIKESI");
  if (maske & NEDEN_HIZ_FARKI_YETERSIZ)      dizi.add("HIZ_FARKI_YETERSIZ");
  if (maske & NEDEN_VIRAJ_MESAFESI_YETERSIZ) dizi.add("VIRAJ_MESAFESI_YETERSIZ");
}

bool brokerBaglan() {
#if MQTT_TLS_KULLAN
  const bool baglandi = sMqtt.connect(
      sIstemciId, MQTT_KULLANICI, MQTT_SIFRE, kTopicStatus, 1, true, "offline");
#else
  const bool baglandi = sMqtt.connect(
      sIstemciId, nullptr, nullptr, kTopicStatus, 1, true, "offline");
#endif

  if (baglandi) {
    sDurumTekrarYayinla = false;
    sMqtt.publish(kTopicStatus, "online", true);
    sMqtt.subscribe(kTopicCmd);
    sMqtt.subscribe(kTopicStatus);
    Serial.printf("[MQTT] Baglandi -> %s:%u (%s)\n",
                  kMqttSunucu, kMqttPort, MQTT_TLS_KULLAN ? "TLS" : "TCP");
  } else {
    Serial.printf("[MQTT] Baglanti basarisiz (rc=%d), 5 sn sonra tekrar denenecek\n", sMqtt.state());
  }
  return baglandi;
}

}  // namespace

void mqttBaslat() {
  const uint64_t mac = ESP.getEfuseMac();
  snprintf(sIstemciId, sizeof(sIstemciId), "v2i-rsu01-%06llX",
           static_cast<unsigned long long>(mac & 0xFFFFFFULL));

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);
  delay(100);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.onEvent(wifiOlayCallback);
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

void mqttGuncelle(uint32_t simdiMs, SistemAyarlari& ayar, MqttGuncellemeSonucu& sonuc) {
  sonuc = MqttGuncellemeSonucu{};

  // 1) Wi-Fi durum kontrolu (non-blocking)
  const wl_status_t wifiDurum = WiFi.status();
  const bool        wifiBagli = (wifiDurum == WL_CONNECTED);
  if (wifiBagli && !sWifiBagliydi) {
    sWifiBagliydi = true;
    Serial.printf("[WIFI] Baglandi | IP: %s\n", WiFi.localIP().toString().c_str());
    // Wi-Fi gelir gelmez MQTT denemesini hemen tetikle
    sSonMqttDenemeMs = simdiMs - Ayarlar::MQTT_YENIDEN_BAGLANMA_MS;
  } else if (!wifiBagli) {
    if (sWifiBagliydi) {
      sWifiBagliydi = false;
      sMqttBagliydi = false;
      Serial.println(F("[WIFI] Baglanti koptu, yeniden baglaniliyor..."));
      sSonWifiDenemeMs = simdiMs;
    }
    // WiFi.setAutoReconnect(true) arka planda zaten dener; yalnizca 15 sn baglanamazsa temiz yeniden baslat
    if ((simdiMs - sSonWifiDenemeMs) >= 15000UL) {
      sSonWifiDenemeMs = simdiMs;
      if (wifiDurum == WL_NO_SSID_AVAIL || sSonWifiHataKodu == 201) {
        Serial.println(F("[WIFI] Ag bulunamadi (kod=201)! Hotspot 2.4 GHz ve SSID adini kontrol edin"));
      } else {
        Serial.printf("[WIFI] Baglanamadi (durum=%d, kod=%u), tekrar deneniyor...\n",
                      static_cast<int>(wifiDurum), sSonWifiHataKodu);
      }
      WiFi.disconnect(false, false);
      WiFi.begin(WIFI_SSID, WIFI_SIFRE);
    }
    return;
  }

  // 2) MQTT baglanti kontrolu (non-blocking)
  if (!sMqtt.connected()) {
    if (sMqttBagliydi) {
      sMqttBagliydi = false;
      Serial.println(F("[MQTT] Broker baglantisi koptu"));
    }
    if ((simdiMs - sSonMqttDenemeMs) >= Ayarlar::MQTT_YENIDEN_BAGLANMA_MS) {
      sSonMqttDenemeMs = simdiMs;
      if (brokerBaglan()) {
        sMqttBagliydi      = true;
        sonuc.yeniBaglandi = true;
      }
    }
    return;
  }

  // 3) Gelen paketleri isle
  sMqtt.loop();

  if (sDurumTekrarYayinla) {
    sDurumTekrarYayinla = false;
    sMqtt.publish(kTopicStatus, "online", true);
    Serial.println(F("[MQTT] Sahte offline algilandi -> status=online yenilendi"));
  }

  if (sGelenKomutVar) {
    gelenKomutuIsle(ayar, sonuc);
  }
}

bool mqttBagliMi() {
  return sMqtt.connected();
}

bool mqttKararYayinla(const SollamaKarari& karar) {
  if (!sMqtt.connected()) {
    return false;
  }

  JsonDocument doc;
  doc["allow"]   = karar.sollamaGuvenli;
  doc["led"]     = karar.sollamaGuvenli ? "YESIL" : "KIRMIZI";
  JsonArray nedenler = doc["reasons"].to<JsonArray>();
  nedenDizisiniDoldur(karar.retNedeniMaskesi, nedenler);
  doc["ttc_s"]   = karar.ttcGecerli ? yuvarla2(karar.ttcSn) : 0.0f;
  doc["hasTtc"]  = karar.ttcGecerli;
  doc["seq"]     = ++sKararSiraNo;

  char tampon[384];
  const size_t uzunluk = serializeJson(doc, tampon, sizeof(tampon));
  if (uzunluk == 0) {
    return false;
  }
  return sMqtt.publish(kTopicDecision, tampon, true);  // retained = true
}

bool mqttTelemetriYayinla(
    const YolDurumu& yol,
    const SistemAyarlari& ayar) {
  if (!sMqtt.connected()) {
    return false;
  }

  const float vACms =
      (yol.mod == CalismaModu::AKTIF_AMBULANS && yol.ambulansHiziOlculdu)
          ? yol.ambulansHiziCms
          : ayar.nominalAmbulansHiziCms;

  JsonDocument doc;
  doc["mode"]        = (yol.mod == CalismaModu::AKTIF_AMBULANS) ? "ACTIVE" : "STANDBY";
  doc["vA_cms"]      = yuvarla1(vACms);
  doc["vA_kmh"]      = yuvarla1(hizCmsToGercekKmh(vACms));
  doc["vLead_cms"]   = yol.ondekiHizTaze ? yuvarla1(yol.ondekiAracHiziCms) : 0.0f;
  doc["vB_cms"]      = yuvarla1(yol.karsiAracHiziCms);
  doc["yB_cm"]       = yuvarla1(yol.karsiAracKonumYCm);
  doc["zoneCount"]   = yol.bolgedekiAracSayisi;
  doc["manualBlock"] = ayar.manuelYasakAktif;

  char tampon[384];
  const size_t uzunluk = serializeJson(doc, tampon, sizeof(tampon));
  if (uzunluk == 0) {
    return false;
  }
  return sMqtt.publish(kTopicTelemetry, tampon, false);
}

bool mqttAyarYayinla(const SistemAyarlari& ayar) {
  if (!sMqtt.connected()) {
    return false;
  }

  JsonDocument doc;
  doc["manualBlock"]     = ayar.manuelYasakAktif;
  doc["safetyFactor"]    = yuvarla2(ayar.guvenlikKatsayisi);
  doc["maxZoneVehicles"] = ayar.maksKonvoyArac;

  char tampon[256];
  const size_t uzunluk = serializeJson(doc, tampon, sizeof(tampon));
  if (uzunluk == 0) {
    return false;
  }
  return sMqtt.publish(kTopicConfig, tampon, true);  // retained = true
}

bool mqttIstatistikYayinla() {
  if (!sMqtt.connected()) {
    return false;
  }

  const GunlukIstatistik ist       = istatistikOku();
  const float            ortHizCms = istatistikOrtalamaHizCmsAl();

  JsonDocument doc;
  doc["totalRight"]      = ist.sagSeritAracSayisi;
  doc["totalLeft"]       = ist.karsiSeritAracSayisi;
  doc["ambulancePasses"] = ist.ambulansGecisSayisi;
  doc["allowCount"]      = ist.yesilKararSayisi;
  doc["denyCount"]       = ist.kirmiziKararSayisi;
  doc["avgSpeedKmh"]     = yuvarla1(hizCmsToGercekKmh(ortHizCms));

  JsonObject retler = doc["denyReasons"].to<JsonObject>();
  retler["oncoming"]  = ist.retKarsiAracSayisi;
  retler["zoneFull"]  = ist.retKonvoySayisi;
  retler["manual"]    = ist.retManuelSayisi;
  retler["speedDiff"] = ist.retHizFarkiSayisi;
  retler["curve"]     = ist.retVirajSayisi;

  char tampon[512];
  const size_t uzunluk = serializeJson(doc, tampon, sizeof(tampon));
  if (uzunluk == 0) {
    return false;
  }
  return sMqtt.publish(kTopicStats, tampon, true);  // retained = true
}
