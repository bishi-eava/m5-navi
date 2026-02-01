#ifndef LOCATION_REPORTER_H
#define LOCATION_REPORTER_H

#include <Arduino.h>

// SDカードから store.php の URL を読み込む
// ファイルが存在しない場合は空文字列を返す（機能無効）
String loadReporterConfig(const char* filepath = "/obus.txt");

// GPS位置情報を store.php に送信
// baseUrl: store.php のベースURL
// lat: 緯度, lng: 経度
// 戻り値: 成功時 true
bool reportLocation(const String& baseUrl, double lat, double lng);

#endif
