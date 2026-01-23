#include "wifi_config.h"
#include <SD.h>

WiFiConfig loadWiFiConfig(const char* filepath) {
    WiFiConfig config;
    config.isValid = false;
    config.ssid[0] = '\0';
    config.password[0] = '\0';

    if (!SD.exists(filepath)) {
        Serial.printf("WiFi config file not found: %s\n", filepath);
        return config;
    }

    File file = SD.open(filepath, FILE_READ);
    if (!file) {
        Serial.printf("Failed to open WiFi config: %s\n", filepath);
        return config;
    }

    String ssid_line = "";
    String pass_line = "";
    int lineCount = 0;

    // 1行目: SSID
    while (file.available() && lineCount == 0) {
        ssid_line = file.readStringUntil('\n');
        ssid_line.trim();
        if (ssid_line.length() > 0 && !ssid_line.startsWith("#")) {
            lineCount++;
        }
    }

    // 2行目: パスワード
    while (file.available() && lineCount == 1) {
        pass_line = file.readStringUntil('\n');
        pass_line.trim();
        if (pass_line.length() > 0 && !pass_line.startsWith("#")) {
            lineCount++;
        }
    }

    file.close();

    if (lineCount < 2) {
        Serial.println("Invalid WiFi config format (need at least 2 lines)");
        return config;
    }

    // SSIDの長さチェック
    if (ssid_line.length() > 32) {
        Serial.println("SSID too long (max 32 characters)");
        return config;
    }

    // パスワードの長さチェック
    if (pass_line.length() > 64) {
        Serial.println("Password too long (max 64 characters)");
        return config;
    }

    // コピー
    ssid_line.toCharArray(config.ssid, sizeof(config.ssid));
    pass_line.toCharArray(config.password, sizeof(config.password));
    config.isValid = true;

    Serial.printf("WiFi config loaded: SSID='%s'\n", config.ssid);
    return config;
}
