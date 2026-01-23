#ifndef UI_CONTROLLER_H
#define UI_CONTROLLER_H

#include <Arduino.h>
#include <M5GFX.h>

class UIController
{
public:
    UIController(M5GFX &display);

    // タッチ入力を処理し、状態を更新
    // touch_detail: M5UnifiedのタッチディテールID
    // 戻り値: true時に画面再描画が必要
    bool handleTouchInput(int touch_detail);

    // UI（ズームスライダーなど）を描画
    void draw(bool wifiConnected = false);

    // ズーム スライダーの位置から許可されたズームレベルを計算
    uint8_t getZoomLevelFromSlider();

    // GPS追従が有効かどうか
    bool isGpsTrackingEnabled() const { return gpsTrackingEnabled; }

    // GPS追従の有効/無効を設定
    void setGpsTrackingEnabled(bool enabled) { gpsTrackingEnabled = enabled; }

    // 最後のユーザーアクション時刻を取得（自動再トラック用）
    uint32_t getLastUserActionTime() const { return lastUserActionMs; }

    // スライダーがアクティブかどうか（ドラッグ中）
    bool isSliderActive() const { return isSliderActive_; }

    // ズームレベルが変更されたかチェック（スライダー操作後）
    bool hasZoomLevelChanged();

    // 現在のズームレベルを取得
    uint8_t getCurrentZoomLevel() const;

    // ドラッグ中かどうかチェック
    bool isDragging() const { return isDragging_; }

    // ドラッグの移動デルタを取得（取得後にリセット）
    void getPanDelta(int &deltaX, int &deltaY)
    {
        deltaX = panDeltaX;
        deltaY = panDeltaY;
        panDeltaX = 0;
        panDeltaY = 0;
    }

    // WiFi indicator drawing (optimization: can be called independently)
    void drawWiFiIndicator(int baseX, int baseY, bool isConnected);

private:
    M5GFX &display;

    // Zoom Slider state
    bool isSliderActive_;
    float sliderPosition;
    uint8_t lastReportedZoomLevel;

    // GPS Tracking state
    bool gpsTrackingEnabled;
    uint32_t lastUserActionMs;

    // Drag state
    bool isDragging_;
    int lastTouchX, lastTouchY;
    int panDeltaX, panDeltaY;

    // UI Constants
    static const int SLIDER_X;
    static const int SLIDER_WIDTH;
    static const int SLIDER_TRACK_TOP;
    static const int SLIDER_TRACK_HEIGHT;
    static const int SLIDER_THUMB_SIZE;

    static const uint8_t allowedZoomLevels[];
    static const int numZoomLevels;

    // Helper functions
    void drawZoomSlider();
    void printTouchLabel(bool wifiConnected);
    void handleSliderInput(int touch_y, bool isPressed, bool wasReleased);
    void handleButtonInput(int touch_x, int touch_y);

    // Zoom level helpers
    uint8_t getNextZoomLevel(uint8_t currentLevel);
    uint8_t getPrevZoomLevel(uint8_t currentLevel);
};

#endif
