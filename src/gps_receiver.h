#ifndef GPS_RECEIVER_H
#define GPS_RECEIVER_H

#include <Arduino.h>

// GPS初期化
void gpsSetup();

// GPS情報更新（毎ループ呼び出し）
void gpsUpdate();

// 測位成功しているか
bool gpsHasFix();

// 緯度取得
double gpsGetLatitude();

// 経度取得
double gpsGetLongitude();

// 捕捉衛星数取得
int gpsGetSatellites();

// 最終位置情報からの経過時間（ms）
uint32_t gpsGetAge();

// HDOP取得（水平精度低下率）
float gpsGetHdop();

#endif
