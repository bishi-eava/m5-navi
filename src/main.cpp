#include <WiFi.h>
#include <Arduino.h>
#include <M5Unified.h>
#include <M5GFX.h>
#include <SD.h>
#include "TileImage.h"
#include "M5TileImageViewer.h"
#include "TileCoordinate.h"
#include "UIController.h"
#include "MapViewController.h"
#include "MarkerRenderer.h"
#include "wifi_config.h"  // WiFi Settings from SD card
#include "certificates.h"  // SSL/TLS Certificates
#include "gps_receiver.h"  // GPS Module
#include "location_reporter.h"  // o-bus Location Reporter

// Display and image source setup
M5GFX display;
TileImage::XYZImageSource gsiImage(1, 18, 256, "https://cyberjapandata.gsi.go.jp/xyz/std", "png");

// Controllers
UIController *uiController = nullptr;
MapViewController *mapViewController = nullptr;
MarkerRenderer *markerRenderer = nullptr;

// WiFi configuration from SD card
WiFiConfig wifiConfig = {0};

// o-bus location reporter URL (loaded from SD card)
String reporterBaseUrl = "";

// Default location (Tokyo)
const double DEFAULT_LAT = 35.689440;
const double DEFAULT_LON = 139.691670;
const int DEFAULT_ZOOM = 7;

// Tile coordinates for default location (pre-calculated)
double default_tile_x = 0;
double default_tile_y = 0;

void printLoading(const char *path, uint8_t level, int col, int row);
void printPoint(void);

void printLoading(const char *path, uint8_t level, int col, int row)
{
    // ファイル名の表示を非表示
}

void printPoint(void)
{
    // ドラッグ中の座標表示（内部処理）
}

void setup()
{
    auto cfg = M5.config();
    M5.begin(cfg);

    // Set speaker volume (0-255, default is typically 64)
    M5.Speaker.setVolume(128);

    Serial.begin(115200);

    // Initialize SD card FIRST (before loading WiFi config)
    Serial.println("Initializing SD card...");
    if (!SD.begin(GPIO_NUM_4, SPI, 40000000))
    {
        Serial.println("SD card initialization failed!");
    }
    else
    {
        Serial.println("SD card initialized successfully");
    }

    // Load WiFi config from SD card
    wifiConfig = loadWiFiConfig("/wifi.txt");

    // Load o-bus reporter config from SD card
    reporterBaseUrl = loadReporterConfig("/obus.txt");

    if (wifiConfig.isValid)
    {
        Serial.println("Starting WiFi connection...");
        WiFi.begin(wifiConfig.ssid, wifiConfig.password);

        // Wait for WiFi connection
        for (int i = 0; i < 10 && WiFi.status() != WL_CONNECTED; i++)
        {
            Serial.print(".");
            delay(1000);
        }
    }
    else
    {
        Serial.println("WiFi config not loaded - running without WiFi");
    }

    Serial.println("\nGSI Map Viewer for M5Stack Core2");

    if (WiFi.isConnected())
    {
        Serial.println("Time sync...");
        configTzTime("JST-9", "ntp.nict.jp");
        struct tm timeinfo;
        getLocalTime(&timeinfo, 60000);
    }

    // Initialize display
    display.begin();
    if (display.width() < display.height())
    {
        display.setRotation(display.getRotation() ^ 1);
    }

    // Initialize GPS
    gpsSetup();
    Serial.println("GPS initialized");

    // Create controllers
    uiController = new UIController(display);
    mapViewController = new MapViewController(display, gsiImage, ca_cert_gsi);
    markerRenderer = new MarkerRenderer(display, mapViewController->getViewport(), gsiImage, *mapViewController);

    // Calculate default location tile coordinates
    TileCoordinate::latLonToTile(&default_tile_x, &default_tile_y, DEFAULT_LAT, DEFAULT_LON, DEFAULT_ZOOM);
    Serial.printf("Default tile coords: x=%.2f, y=%.2f\n", default_tile_x, default_tile_y);

    // Initialize map with default location
    mapViewController->initializeDefaultLocation(default_tile_x, default_tile_y, DEFAULT_ZOOM);
    mapViewController->setFrame({0, 0, (uint32_t)(display.width() - 20), (uint32_t)(display.height() - 8)});

    // Set up map viewer callback
    mapViewController->getViewer().willLoadImageCallback = printLoading;

    Serial.println("Setup complete - drawing initial screen");

    // Initial draw
    mapViewController->draw(false);
    uiController->draw();

    Serial.println("Initial screen drawn");
}

void loop()
{
    bool redraw = false;
    bool moving = false;
    static bool was_moving = false;
    uint32_t now = millis();

    // GPS状態の定期チェック用
    static uint32_t lastGpsStatusCheckMs = 0;
    static bool lastGpsStatus = false;
    const uint32_t GPS_STATUS_CHECK_INTERVAL = 1000;  // 1秒ごと

    M5.update();
    gpsUpdate();  // Update GPS data every loop

    // Handle touch input
    for (int touch_id = 0; touch_id < M5.Touch.getCount(); touch_id++)
    {
        if (uiController->handleTouchInput(touch_id))
        {
            redraw = true;
        }
    }

    // Update GPS tracking and get current UI state
    bool gpsTrackingEnabled = uiController->isGpsTrackingEnabled();
    static bool lastGpsTrackingEnabled = false;

    // GPS:OFFからGPS:ONへの切り替えを検出（即座に地図を移動）
    if (gpsTrackingEnabled && !lastGpsTrackingEnabled)
    {
        // 即座にGPS位置に移動
        mapViewController->moveToGpsLocation();
        mapViewController->resetGpsUpdateTimer();
        redraw = true;
    }

    // GPS tracking update
    if (gpsTrackingEnabled)
    {
        if (mapViewController->updateGpsTracking(gpsTrackingEnabled))
        {
            redraw = true;
        }
    }

    lastGpsTrackingEnabled = gpsTrackingEnabled;

    // o-bus 位置情報送信（5秒ごと、GPS Fix + WiFi接続時）
    static uint32_t lastReportMs = 0;
    const uint32_t REPORT_INTERVAL = 5000;

    if (reporterBaseUrl.length() > 0 && now - lastReportMs >= REPORT_INTERVAL) {
        if (WiFi.isConnected() && gpsHasFix() && gpsGetAge() < 10000) {
            reportLocation(reporterBaseUrl, gpsGetLatitude(), gpsGetLongitude());
            lastReportMs = now;
        }
    }

    // GPS状態の定期チェック（1秒ごと）
    if (now - lastGpsStatusCheckMs >= GPS_STATUS_CHECK_INTERVAL)
    {
        lastGpsStatusCheckMs = now;

        // GPS状態取得（タイムアウト考慮）
        const uint32_t GPS_DATA_TIMEOUT = 10000;
        bool currentGpsStatus = gpsHasFix() && (gpsGetAge() < GPS_DATA_TIMEOUT);

        // GPS状態が変化したら再描画
        if (currentGpsStatus != lastGpsStatus)
        {
            lastGpsStatus = currentGpsStatus;
            redraw = true;
        }
    }


    // WiFi再接続チェック（10秒ごと）
    static uint32_t lastWifiCheckMs = 0;
    const uint32_t WIFI_CHECK_INTERVAL = 10000;  // 10秒ごと
    static bool wifiReconnecting = false;
    static uint32_t wifiReconnectStartMs = 0;
    const uint32_t WIFI_RECONNECT_TIMEOUT = 2000;  // 2秒タイムアウト

    if (now - lastWifiCheckMs >= WIFI_CHECK_INTERVAL)
    {
        lastWifiCheckMs = now;

        if (WiFi.status() != WL_CONNECTED && wifiConfig.isValid && !wifiReconnecting)
        {
            // WiFi再接続を開始（非ブロッキング）
            WiFi.begin(wifiConfig.ssid, wifiConfig.password);
            wifiReconnecting = true;
            wifiReconnectStartMs = now;
        }
    }

    // WiFi再接続の状態確認（再接続中のみ）
    if (wifiReconnecting)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            // 接続成功
            wifiReconnecting = false;
        }
        else if (now - wifiReconnectStartMs >= WIFI_RECONNECT_TIMEOUT)
        {
            // タイムアウト
            wifiReconnecting = false;
        }
    }

    // Update zoom level if changed
    if (uiController->hasZoomLevelChanged())
    {
        M5.Speaker.tone(440, 50);  // Play 440Hz beep for 50ms
        mapViewController->setZoomLevel(uiController->getCurrentZoomLevel());
        redraw = true;
    }

    // Handle map dragging
    if (uiController->isDragging())
    {
        int deltaX, deltaY;
        uiController->getPanDelta(deltaX, deltaY);
        if (deltaX != 0 || deltaY != 0)
        {
            mapViewController->panMap(deltaX, deltaY);
            moving = true;
            redraw = true;
        }
    }
    else if (was_moving)
    {
        // Drag ended - trigger final redraw
        moving = false;
        was_moving = false;
        // ドラッグ終了後の即座なGPS更新を防ぐため、タイマーをリセット
        mapViewController->resetGpsUpdateTimer();
        redraw = true;
    }

    was_moving = moving;

    // Optimization 1: WiFi state check (once per second instead of every frame)
    static uint32_t lastWifiStateCheckMs = 0;
    static bool lastWifiConnected = false;
    const uint32_t WIFI_STATE_CHECK_INTERVAL = 1000;  // 1秒ごと

    if (now - lastWifiStateCheckMs >= WIFI_STATE_CHECK_INTERVAL)
    {
        lastWifiStateCheckMs = now;
        bool wifiConnected = WiFi.isConnected();
        if (wifiConnected != lastWifiConnected)
        {
            lastWifiConnected = wifiConnected;
            redraw = true;

            // Optimization: Draw WiFi indicator independently (not part of full UI redraw)
            int wifiIconX = display.width() - 20 + 10;
            int wifiIconY = display.height() - 8 + 4;
            uiController->drawWiFiIndicator(wifiIconX, wifiIconY, wifiConnected);
        }
    }

    // Optimization 2: Conditional UI rendering (only redraw when UI state changes)
    static bool lastSliderActive = false;
    bool currentSliderActive = uiController->isSliderActive();
    bool sliderStateChanged = (currentSliderActive != lastSliderActive);
    lastSliderActive = currentSliderActive;

    bool shouldRedrawUI = redraw || sliderStateChanged;

    if (shouldRedrawUI)
    {
        // UI描画（再描画フラグまたはスライダー状態変化時）
        uiController->draw(lastWifiConnected);

        if (moving)
        {
            // Draw map only during movement (no markers to reduce flicker)
            mapViewController->draw(true);
            printPoint();
        }
        else
        {
            // Full render: map + markers
            mapViewController->draw(false);
            markerRenderer->drawGpsMarker(gpsTrackingEnabled);
        }
    }

    // Optimization 3: Adaptive frame rate control (non-blocking)
    // 15 FPS (67ms) during download, 30 FPS (33ms) otherwise
    static uint32_t last_frame_time = 0;
    uint32_t target_frame_ms = mapViewController->isDownloading() ? 67 : 33;

    if (now - last_frame_time < target_frame_ms)
    {
        return;  // 次のフレームまで待機（描画スキップ）
    }

    last_frame_time = now;
}
