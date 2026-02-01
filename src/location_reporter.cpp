#include "location_reporter.h"
#include <SD.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>

String loadReporterConfig(const char* filepath) {
    if (!SD.exists(filepath)) {
        Serial.printf("Reporter config not found: %s (feature disabled)\n", filepath);
        return "";
    }

    File file = SD.open(filepath, FILE_READ);
    if (!file) {
        Serial.printf("Failed to open reporter config: %s\n", filepath);
        return "";
    }

    String url = "";
    while (file.available()) {
        String line = file.readStringUntil('\n');
        line.trim();
        if (line.length() > 0 && !line.startsWith("#")) {
            url = line;
            break;
        }
    }
    file.close();

    if (url.length() > 0) {
        Serial.printf("Reporter URL loaded: %s\n", url.c_str());
    } else {
        Serial.println("Reporter config empty (feature disabled)");
    }

    return url;
}

bool reportLocation(const String& baseUrl, double lat, double lng) {
    if (baseUrl.length() == 0) return false;
    if (!WiFi.isConnected()) return false;

    time_t now = time(nullptr);
    if (now < 1700000000) {
        Serial.println("Reporter: NTP not synced yet, skipping");
        return false;
    }

    String url = baseUrl;
    url += "?timestamp=";
    url += String((unsigned long)now);
    url += "&lat=";
    url += String(lat, 6);
    url += "&lng=";
    url += String(lng, 6);

    Serial.printf("Reporter: %s\n", url.c_str());

    HTTPClient http;
    http.setTimeout(2000);
    http.begin(url);

    int httpCode = http.GET();
    http.end();

    if (httpCode == HTTP_CODE_OK) {
        Serial.printf("Reporter: OK (%d)\n", httpCode);
        return true;
    } else {
        Serial.printf("Reporter: failed (%d)\n", httpCode);
        return false;
    }
}
