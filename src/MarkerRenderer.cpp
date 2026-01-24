#include "MarkerRenderer.h"
#include "TileCoordinate.h"
#include "gps_receiver.h"
#include "MapViewController.h"

// Marker colors
const uint16_t MarkerRenderer::OUTER_CIRCLE_COLOR = 0xFFFF;    // White
const uint16_t MarkerRenderer::GOOD_ACCURACY_COLOR = 0x001F;   // Blue
const uint16_t MarkerRenderer::POOR_ACCURACY_COLOR = 0xF800;   // Red

// Marker sizes
const int MarkerRenderer::OUTER_RADIUS = 12;
const int MarkerRenderer::INNER_RADIUS = 8;

// HDOP thresholds
const float MarkerRenderer::HDOP_GOOD_THRESHOLD = 3.0f;

MarkerRenderer::MarkerRenderer(M5GFX &disp, const TileImage::Viewport &vp, const TileImage::ImageSource &imgSrc, class MapViewController &mapViewCtrl)
    : display(disp), viewport(vp), imageSource(imgSrc), mapViewController(mapViewCtrl)
{
}

void MarkerRenderer::drawGpsMarker(bool gpsTrackingEnabled)
{
    // GPS:OFF状態では描画しない
    if (!gpsTrackingEnabled)
        return;

    // GPS信号の確認
    if (!gpsHasFix())
        return;

    // GPS データの鮮度をチェック
    uint32_t age = gpsGetAge();
    if (age > 10000)  // 10 seconds timeout
        return;

    double lat = gpsGetLatitude();
    double lon = gpsGetLongitude();

    // 緯度経度からタイル座標に変換
    double tile_x, tile_y;
    TileCoordinate::latLonToTile(&tile_x, &tile_y, lat, lon, viewport.level);

    // キャッシュ判定：地図再描画、HDOP色、GPS ON/OFF、GPS Fix状態が変わったら再描画
    float hdop = gpsGetHdop();
    uint16_t inner_color = (hdop < HDOP_GOOD_THRESHOLD) ? GOOD_ACCURACY_COLOR : POOR_ACCURACY_COLOR;
    uint32_t currentMapDrawCount = mapViewController.getDrawCount();
    bool currentGpsHasFix = true;  // この時点では GPS Fix がある（上記の判定で確認済み）

    if (currentMapDrawCount == lastMapDrawCount &&
        inner_color == lastMarkerColor &&
        gpsTrackingEnabled == lastGpsTrackingEnabled &&
        currentGpsHasFix == lastGpsHasFix)
    {
        return;  // すべての条件が変わっていないのでスキップ
    }

    // キャッシュ更新
    lastMapDrawCount = currentMapDrawCount;
    lastMarkerColor = inner_color;
    lastGpsTrackingEnabled = gpsTrackingEnabled;
    lastGpsHasFix = currentGpsHasFix;

    // タイル座標をイメージピクセル座標に変換（1タイル = 256ピクセル）
    double image_x = tile_x * 256;
    double image_y = tile_y * 256;

    // 現在のビューポート中心のイメージピクセル座標を計算
    uint32_t max_image = 256 << viewport.level;
    double viewport_center_x = viewport.x * max_image;
    double viewport_center_y = viewport.y * max_image;

    // フレーム情報を取得（地図描画領域と一致させる）
    const TileImage::Rect& frame = mapViewController.getFrame();

    // スクリーン座標に変換（フレームサイズを基準に計算）
    int screen_x = (int)(image_x - viewport_center_x) + frame.w / 2;
    int screen_y = (int)(image_y - viewport_center_y) + frame.h / 2;

    // 画面外判定（マージンあり）
    int margin = OUTER_RADIUS + 5;
    if (screen_x < -margin || screen_x > (int)frame.w + margin ||
        screen_y < -margin || screen_y > (int)frame.h + margin)
    {
        // マーカーが画面外なので描画しない
        return;
    }

    // Draw marker
    // Outer circle (white)
    display.fillCircle(screen_x, screen_y, OUTER_RADIUS, OUTER_CIRCLE_COLOR);

    // Inner circle (HDOP-based color)
    display.fillCircle(screen_x, screen_y, INNER_RADIUS, inner_color);
}
