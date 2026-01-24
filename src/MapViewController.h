#ifndef MAP_VIEW_CONTROLLER_H
#define MAP_VIEW_CONTROLLER_H

#include <Arduino.h>
#include <M5GFX.h>
#include "TileImage.h"
#include "M5TileImageViewer.h"

class MapViewController
{
public:
    MapViewController(M5GFX &display, TileImage::ImageSource &imageSource, const char *ca = NULL);

    // マップを描画（moving=true時はマーカーなし）
    void draw(bool moving = false);

    // GPS位置追従を有効にし、地図中心をGPS位置に移動
    void moveToGpsLocation();

    // マップのズームレベルを設定
    void setZoomLevel(uint8_t zoomLevel);

    // マップをドラッグ操作で移動
    void panMap(int deltaX, int deltaY);

    // GPS追従状態を確認
    bool isTrackingGpsLocation() const;

    // 最後のGPS更新時刻を取得
    uint32_t getLastGpsUpdateTime() const { return lastGpsUpdateMs; }

    // GPS追従を更新（タイマー制御）
    bool updateGpsTracking(bool trackingEnabled);

    // GPS更新タイマーをリセット（即座な更新を防ぐ）
    void resetGpsUpdateTimer() { lastGpsUpdateMs = millis(); }

    // ビューポートの参照取得（外部参照用）
    TileImage::Viewport &getViewport() { return viewer.viewport; }

    // ビューアの参照取得
    M5TileImageViewer &getViewer() { return viewer; }

    // 描画フレームの設定
    void setFrame(TileImage::Rect frame) { viewer.setFrame(frame); }

    // 描画フレームの取得
    const TileImage::Rect& getFrame() const { return viewer.frame; }

    // 描画カウンタを取得
    uint32_t getDrawCount() const { return drawCount; }

    // 初期化（デフォルト位置とズームレベルを設定）
    void initializeDefaultLocation(double defaultX, double defaultY, int defaultZ);

    // ダウンロード状態を取得
    bool isDownloading() const {
        return viewer.isDownloading();
    }

private:
    M5GFX &display;
    M5TileImageViewer viewer;

    uint32_t lastGpsUpdateMs;
    uint32_t drawCount = 0;

    // GPS tracking constants
    static const uint32_t GPS_UPDATE_INTERVAL;   // 5 seconds
    static const uint32_t AUTO_RETRACK_DELAY;    // 10 seconds
    static const uint32_t GPS_DATA_TIMEOUT;      // 10 seconds
};

#endif
