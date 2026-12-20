// =============================================================================
// Akilli Sollama Sistemi (V2I) - RSU (Yol Kenari Birimi)
// Hedef Kart : ESP32 DevKit V1 (30 Pin) - Arduino IDE
// Mimari     : Moduler, kesme tabanli, non-blocking, saf karar motoru + MQTT
// =============================================================================

#include <Arduino.h>
#include <math.h>

#include "ayarlar.h"
#include "istatistik_yoneticisi.h"
#include "mqtt_yoneticisi.h"
#include "sensor_kapilari.h"
#include "seri_komutlar.h"
#include "sollama_motoru.h"
#include "veri_tipleri.h"

namespace {

SistemAyarlari gAyarlar{};
SollamaKarari  gOncekiKarar{};
bool           gOncekiKararVar     = false;
bool           gOtomatikYazdir     = false;  // Varsayilan: sessiz olay odakli mod (spam yok)
bool           gDetayLog           = false;  // 'detay ac' ile IR-1 ve kinematik gorulur
uint32_t       gSonYazdirmaMs      = 0;
uint32_t       gSonHeartbeatMs     = 0;
uint32_t       gSonTelemetriMs     = 0;

bool kapiOlaylariniIstatistigeIsle(const KapiOlaylari& olaylar) {
  bool degisti = false;
  if (olaylar.ambulansOlculdu) {
    istatistikSagAracKaydet(olaylar.ambulansHiziCms, true, true);
    degisti = true;
  }
  if (olaylar.ondekiAracOlculdu) {
    istatistikSagAracKaydet(olaylar.ondekiAracHiziCms, true, false);
    degisti = true;
  }
  if (olaylar.sagCikisHizsiz) {
    istatistikSagAracKaydet(0.0f, false, false);
    degisti = true;
  }
  if (olaylar.karsiAracOlculdu) {
    istatistikKarsiAracKaydet(olaylar.karsiAracHiziCms);
    degisti = true;
  }
  return degisti;
}

bool ayarDegistiMi(const SistemAyarlari& a, const SistemAyarlari& b) {
  return (a.manuelYasakAktif != b.manuelYasakAktif) ||
         (a.maksKonvoyArac != b.maksKonvoyArac) ||
         (fabsf(a.guvenlikKatsayisi - b.guvenlikKatsayisi) > 0.005f);
}

bool telemetriOlayiOlduMu(const KapiOlaylari& olaylar, const MqttGuncellemeSonucu& mqttSonuc) {
  return olaylar.ambulansOlculdu || olaylar.ondekiAracOlculdu || olaylar.sagCikisHizsiz ||
         olaylar.konvoydanCikildi || olaylar.karsiAracGirdi || olaylar.karsiAracOlculdu ||
         olaylar.karsiSeritBosaldi || olaylar.virajYasagiBasladi || olaylar.virajYasagiBitti ||
         mqttSonuc.sayacSifirlandi || mqttSonuc.ayarDegisti;
}

}  // namespace

void setup() {
  Serial.begin(Ayarlar::SERI_PORT_HIZI);
  delay(300);

  // 1) Alt modulleri baslat
  istatistikBaslat();
  sensorKapilariBaslat();
  mqttBaslat();

  // 2) Kisa baslangic bilgisini yazdir
  seriBaslangicYazdir(gAyarlar);

  const uint32_t simdiMs = millis();
  gSonYazdirmaMs  = simdiMs;
  gSonHeartbeatMs = simdiMs;
  gSonTelemetriMs = simdiMs;
}

void loop() {
  const uint32_t       simdiMs      = millis();
  const SistemAyarlari oncekiAyar   = gAyarlar;

  // 1) IR/Hall sensor kapilarini guncelle
  KapiOlaylari olaylar{};
  sensorKapilariGuncelle(simdiMs, olaylar);

  // 2) Yeni sensor olaylarini istatistiklere kaydet ve kisa tek satir logla
  const YolDurumu olayAnindakiYol = sensorKapilariYolDurumuAl(simdiMs);
  bool istatistikDegisti          = kapiOlaylariniIstatistigeIsle(olaylar);
  seriKapiOlaylariniYazdir(
      olaylar, olayAnindakiYol.bolgedekiAracSayisi, gAyarlar.maksKonvoyArac, gDetayLog);

  // 3) Seri Monitor ve MQTT komutlarini isle (non-blocking)
  const SeriKomutSonucu seriSonuc = seriKomutlariGuncelle(simdiMs, gAyarlar, gOtomatikYazdir, gDetayLog);
  MqttGuncellemeSonucu  mqttSonuc{};
  mqttGuncelle(simdiMs, gAyarlar, mqttSonuc);
  if (mqttSonuc.istatistikSifirlandi || seriSonuc.istatistikSifirlandi) {
    istatistikDegisti = true;
  }

  // 4) Guncel yol verisiyle saf karar motorunu calistir (Hibrit Kinematik + TTC)
  const YolDurumu     yol   = sensorKapilariYolDurumuAl(simdiMs);
  const SollamaKarari karar = sollamaKarariHesapla(yol, gAyarlar);

  // 5) Ambulans gecisi olculdugunde kesin karar istatistigini kaydet
  if (olaylar.ambulansOlculdu) {
    istatistikKararKaydet(karar);
    istatistikDegisti = true;
  }

  // 6) Karar degistiyse Seri Monitor'e yaz + MQTT'ye (retained) aninda gonder
  const bool kararDegisti =
      !gOncekiKararVar ||
      (karar.sollamaGuvenli != gOncekiKarar.sollamaGuvenli) ||
      (karar.retNedeniMaskesi != gOncekiKarar.retNedeniMaskesi);

  if (kararDegisti) {
    seriKararDegisiminiYazdir(karar, yol, gAyarlar, gDetayLog);
    gOncekiKarar    = karar;
    gOncekiKararVar = true;
  }

  // NodeMCU fail-safe watchdog icin karar degisiminde, yeni baglantida veya her 2 sn'de yayinla
  const bool heartbeatZamani = (simdiMs - gSonHeartbeatMs) >= Ayarlar::MQTT_HEARTBEAT_ARALIGI_MS;
  if (mqttBagliMi() && (kararDegisti || mqttSonuc.yeniBaglandi || heartbeatZamani)) {
    mqttKararYayinla(karar);
    gSonHeartbeatMs = simdiMs;
  }

  // 7) Ayarlar degistiyse veya yeni baglandiysa retained config topic'ini guncelle
  const bool ayarlarDegisti = ayarDegistiMi(oncekiAyar, gAyarlar) || mqttSonuc.ayarDegisti;
  if (mqttBagliMi() && (mqttSonuc.yeniBaglandi || ayarlarDegisti)) {
    mqttAyarYayinla(gAyarlar);
  }

  // 8) Telemetri (olay aninda veya 1.5 sn periyodik) ve istatistik (retained) yayini
  const bool telemetriZamani = (simdiMs - gSonTelemetriMs) >= Ayarlar::MQTT_TELEMETRI_ARALIGI_MS;
  if (mqttBagliMi() &&
      (mqttSonuc.yeniBaglandi || seriSonuc.yolDegisti || telemetriOlayiOlduMu(olaylar, mqttSonuc) || telemetriZamani)) {
    mqttTelemetriYayinla(yol, gAyarlar);
    gSonTelemetriMs = simdiMs;
  }

  if (mqttBagliMi() && (mqttSonuc.yeniBaglandi || istatistikDegisti)) {
    mqttIstatistikYayinla();
  }

  // 9) Sadece 'durum' yazildiginda (veya 'oto ac' aktifse) Seri ozet yazdir
  if (seriSonuc.durumIstendi ||
      (gOtomatikYazdir && (simdiMs - gSonYazdirmaMs) >= Ayarlar::DURUM_YAZDIRMA_ARALIGI_MS)) {
    seriDurumYazdir(karar, yol, gAyarlar);
    gSonYazdirmaMs = simdiMs;
  }

  // 10) Buyuk veri sayaclarini flash dostu aralikla NVS'e kaydet
  istatistikGuncelle(simdiMs);
}
