#include <M5Unified.h>
#include <TinyGPS++.h>
#include "gps_receiver.h"

// === GPS module (AT6668) serial ===
static constexpr uint32_t GPS_BAUD = 115200;
static constexpr int GPS_RX = 19;
static constexpr int GPS_TX = 27;

TinyGPSPlus gps;

// 一時的に生NMEAを見たいときは true にする（必要なら）
static constexpr bool DEBUG_RAW_NMEA = false;
// QZSS をカウントする際に SNR が 0（未ロック）のものは除外する
static constexpr int MIN_QZ_SNR = 1;

// ---- GSV helpers -----------------------------------------------------------
// AT6668 は設定/ファーム/出力モードによって、QZSS が
//  - GQGSV に出る場合
//  - GPGSV や GNGSV に混ざって出る場合
// があるので、どれに出ても拾えるようにする。

// GQGSV（QZSS専用になっている時用）
TinyGPSCustom qzSatId1(gps, "GQGSV", 4);
TinyGPSCustom qzSatId2(gps, "GQGSV", 8);
TinyGPSCustom qzSatId3(gps, "GQGSV", 12);
TinyGPSCustom qzSatId4(gps, "GQGSV", 16);
TinyGPSCustom qzSnr1(gps, "GQGSV", 7);
TinyGPSCustom qzSnr2(gps, "GQGSV", 11);
TinyGPSCustom qzSnr3(gps, "GQGSV", 15);
TinyGPSCustom qzSnr4(gps, "GQGSV", 19);

// GPGSV（GPS用のつもりでも QZSS(PRN 193〜) が混ざる個体がある）
TinyGPSCustom gpSatId1(gps, "GPGSV", 4);
TinyGPSCustom gpSatId2(gps, "GPGSV", 8);
TinyGPSCustom gpSatId3(gps, "GPGSV", 12);
TinyGPSCustom gpSatId4(gps, "GPGSV", 16);
TinyGPSCustom gpSnr1(gps, "GPGSV", 7);
TinyGPSCustom gpSnr2(gps, "GPGSV", 11);
TinyGPSCustom gpSnr3(gps, "GPGSV", 15);
TinyGPSCustom gpSnr4(gps, "GPGSV", 19);

// GNGSV（出る設定のときはここにまとめて来る）
TinyGPSCustom gnSatId1(gps, "GNGSV", 4);
TinyGPSCustom gnSatId2(gps, "GNGSV", 8);
TinyGPSCustom gnSatId3(gps, "GNGSV", 12);
TinyGPSCustom gnSatId4(gps, "GNGSV", 16);
TinyGPSCustom gnSnr1(gps, "GNGSV", 7);
TinyGPSCustom gnSnr2(gps, "GNGSV", 11);
TinyGPSCustom gnSnr3(gps, "GNGSV", 15);
TinyGPSCustom gnSnr4(gps, "GNGSV", 19);

// ---- RX stats / caches -----------------------------------------------------
static uint32_t totalBytes = 0;
static uint32_t bytesThisSec = 0;
static uint32_t lastRxMs = 0;

// 位置情報キャッシュ（最後に取れた値）
static double lastLat = 0.0;
static double lastLng = 0.0;
static bool   haveFix = false;
static int    lastSatellites = 0;
static float  lastSpeed = 0.0f;
static float  lastAltitude = 0.0f;
static float  lastHdop = 99.9f;  // HDOP（水平精度低下率）デフォルトは悪い値

// GPS信号喪失タイムアウト管理
static uint32_t lastLocationUpdateMs = 0;
static const uint32_t GPS_FIX_TIMEOUT = 10000;  // 10 seconds

// ---- QZSS aggregation ------------------------------------------------------
// QZSS PRN は一般に 193〜199（まずここを拾うのが安全）
static bool isQzssPrn(int prn) {
  return (prn >= 193 && prn <= 199);
}

// GQGSV は QZSS を 1〜7 のスロット番号で出すことがあるので 193〜 に正規化
static int normalizeQzssPrn(int prn, bool fromGq) {
  if (fromGq && prn > 0 && prn <= 10) {
    return prn + 192;  // 1->193, 2->194, ... 7->199
  }
  return prn;
}

// 「もしかしてQZSSかも？」な PRN を拾う用（180〜210 を観察）
static bool isMaybeQzssPrn(int prn) {
  return (prn >= 180 && prn <= 210);
}

static int qzssSatellites[10];
static int qzssCount = 0;
static int maybeQzssSatellites[12];
static int maybeQzssCount = 0;

static void resetQzss() {
  qzssCount = 0;
  for (int i = 0; i < 10; i++) qzssSatellites[i] = 0;

  maybeQzssCount = 0;
  for (int i = 0; i < 12; i++) maybeQzssSatellites[i] = 0;
}

static void addQzss(int prn) {
  if (!isQzssPrn(prn)) return;

  // 重複排除
  for (int i = 0; i < qzssCount; i++) {
    if (qzssSatellites[i] == prn) return;
  }

  // 上限ガード
  if (qzssCount < 10) {
    qzssSatellites[qzssCount++] = prn;
  }
}

static void addMaybeQzss(int prn) {
  if (!isMaybeQzssPrn(prn)) return;
  for (int i = 0; i < maybeQzssCount; i++) {
    if (maybeQzssSatellites[i] == prn) return;
  }
  if (maybeQzssCount < 12) {
    maybeQzssSatellites[maybeQzssCount++] = prn;
  }
}

static void addQzssFromCustom(TinyGPSCustom& prnField, bool fromGq,
                              TinyGPSCustom* snrField) {
  if (!prnField.isValid()) return;

  // SNR が取れていて 0 以下ならカウントしない（未ロックを除外）
  if (snrField && snrField->isValid()) {
    int snr = atoi(snrField->value());
    if (snr < MIN_QZ_SNR) return;
  }

  int raw = atoi(prnField.value());
  int prn = normalizeQzssPrn(raw, fromGq);
  addQzss(prn);
  addMaybeQzss(prn);
}


void gpsSetup() {
  Serial1.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  resetQzss();
}

void gpsUpdate() {
  // Read GPS UART
  while (Serial1.available()) {
    char ch = (char)Serial1.read();
    totalBytes++;
    bytesThisSec++;
    lastRxMs = millis();

    if (DEBUG_RAW_NMEA) {
      Serial.write(ch);
    }

    gps.encode(ch);
  }

  // Update caches
  if (gps.location.isUpdated()) {
    lastLat = gps.location.lat();
    lastLng = gps.location.lng();
    haveFix = gps.location.isValid();
    lastLocationUpdateMs = millis();  // GPS位置情報が更新された時刻を記録
  }

  if (gps.satellites.isUpdated()) {
    lastSatellites = gps.satellites.value();
  }

  if (gps.speed.isUpdated()) {
    lastSpeed = gps.speed.kmph();
  }

  if (gps.altitude.isUpdated()) {
    lastAltitude = gps.altitude.meters();
  }

  if (gps.hdop.isUpdated()) {
    lastHdop = gps.hdop.hdop();
  }

  // GSV handlers - collect QZSS data from all possible sources
  if (gpSatId1.isUpdated() || gpSatId2.isUpdated() || gpSatId3.isUpdated() || gpSatId4.isUpdated()) {
    addQzssFromCustom(gpSatId1, false, &gpSnr1);
    addQzssFromCustom(gpSatId2, false, &gpSnr2);
    addQzssFromCustom(gpSatId3, false, &gpSnr3);
    addQzssFromCustom(gpSatId4, false, &gpSnr4);
  }

  if (qzSatId1.isUpdated() || qzSatId2.isUpdated() || qzSatId3.isUpdated() || qzSatId4.isUpdated()) {
    addQzssFromCustom(qzSatId1, true, &qzSnr1);
    addQzssFromCustom(qzSatId2, true, &qzSnr2);
    addQzssFromCustom(qzSatId3, true, &qzSnr3);
    addQzssFromCustom(qzSatId4, true, &qzSnr4);
  }

  if (gnSatId1.isUpdated() || gnSatId2.isUpdated() || gnSatId3.isUpdated() || gnSatId4.isUpdated()) {
    addQzssFromCustom(gnSatId1, false, &gnSnr1);
    addQzssFromCustom(gnSatId2, false, &gnSnr2);
    addQzssFromCustom(gnSatId3, false, &gnSnr3);
    addQzssFromCustom(gnSatId4, false, &gnSnr4);
  }

  // GPS信号喪失を検出（最終更新から10秒以上経過）
  if (haveFix && (millis() - lastLocationUpdateMs > GPS_FIX_TIMEOUT)) {
    haveFix = false;
  }
}

// Public API functions
bool gpsHasFix() {
  return haveFix;
}

double gpsGetLatitude() {
  return lastLat;
}

double gpsGetLongitude() {
  return lastLng;
}

int gpsGetSatellites() {
  return lastSatellites;
}

uint32_t gpsGetAge() {
  return gps.location.age();
}

float gpsGetHdop() {
  return lastHdop;
}
