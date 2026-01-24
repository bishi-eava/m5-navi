#include <M5Unified.h>
#include "MapViewController.h"
#include "TileCoordinate.h"
#include "gps_receiver.h"

// GPS tracking constants
const uint32_t MapViewController::GPS_UPDATE_INTERVAL = 5000;   // 5 seconds
const uint32_t MapViewController::AUTO_RETRACK_DELAY = 10000;   // 10 seconds
const uint32_t MapViewController::GPS_DATA_TIMEOUT = 10000;     // 10 seconds

MapViewController::MapViewController(M5GFX &disp, TileImage::ImageSource &imageSource, const char *ca)
    : display(disp), viewer(disp, imageSource, 28, ca), lastGpsUpdateMs(0)
{
}

void MapViewController::initializeDefaultLocation(double defaultX, double defaultY, int defaultZ)
{
    // タイル座標をビューポート座標に変換
    float viewport_x, viewport_y;
    viewer.imageSource.imageToViewportPoint(defaultZ, defaultX * 256, defaultY * 256, &viewport_x, &viewport_y);

    // ビューポートを設定
    viewer.viewport.setLevel(defaultZ);
    viewer.viewport.moveTo(viewport_x, viewport_y);

    // キャッシュを準備
    viewer.prepareCache();

    // GPS更新タイマーを初期化（初期化直後の即座な更新を防ぐ）
    lastGpsUpdateMs = millis();
}

void MapViewController::moveToGpsLocation()
{
    if (!gpsHasFix())
        return;

    // GPS データの鮮度をチェック
    uint32_t age = gpsGetAge();
    if (age > GPS_DATA_TIMEOUT)
        return;

    double lat = gpsGetLatitude();
    double lon = gpsGetLongitude();

    // 緯度経度からタイル座標に変換
    double tile_x, tile_y;
    TileCoordinate::latLonToTile(&tile_x, &tile_y, lat, lon, viewer.viewport.level);

    // タイル座標をイメージピクセル座標に変換（1タイル = 256ピクセル）
    double image_x = tile_x * 256;
    double image_y = tile_y * 256;

    // ビューポート座標に変換
    float viewport_x, viewport_y;
    viewer.imageSource.imageToViewportPoint(viewer.viewport.level, image_x, image_y, &viewport_x, &viewport_y);

    // マップ中心をGPS位置に移動
    viewer.viewport.moveTo(viewport_x, viewport_y);

    lastGpsUpdateMs = millis();
}

void MapViewController::draw(bool moving)
{
    drawCount++;
    viewer.draw(moving);
}

void MapViewController::setZoomLevel(uint8_t zoomLevel)
{
    viewer.viewport.setLevel(zoomLevel);
}

void MapViewController::panMap(int deltaX, int deltaY)
{
    // ビューポート座標系でのデルタを計算
    float dx, dy;
    viewer.imageSource.imageToViewportPoint(viewer.viewport.level, -deltaX, -deltaY, &dx, &dy);
    viewer.viewport.move(dx, dy);
}

bool MapViewController::updateGpsTracking(bool trackingEnabled)
{
    if (!trackingEnabled)
        return false;

    // GPS信号喪失を確認
    if (gpsHasFix())
    {
        uint32_t age = gpsGetAge();
        if (age > GPS_DATA_TIMEOUT)
        {
            // GPS信号喪失
            return false;
        }

        // GPS更新タイマー
        uint32_t now = millis();
        if (now - lastGpsUpdateMs >= GPS_UPDATE_INTERVAL)
        {
            moveToGpsLocation();
            return true;
        }
    }
    else
    {
        return false;
    }

    return false;
}

bool MapViewController::isTrackingGpsLocation() const
{
    return gpsHasFix() && (gpsGetAge() < GPS_DATA_TIMEOUT);
}
