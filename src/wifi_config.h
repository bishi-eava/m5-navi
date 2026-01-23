#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include <Arduino.h>

struct WiFiConfig {
    char ssid[33];      // 32文字 + null終端
    char password[65];  // 64文字 + null終端
    bool isValid;
};

// SDカードからWiFi設定を読み込む
WiFiConfig loadWiFiConfig(const char* filepath = "/wifi.txt");

#endif
