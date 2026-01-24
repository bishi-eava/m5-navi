#ifndef MARKER_RENDERER_H
#define MARKER_RENDERER_H

#include <Arduino.h>
#include <M5GFX.h>
#include "TileImage.h"

class MarkerRenderer
{
public:
    MarkerRenderer(M5GFX &display, const TileImage::Viewport &viewport, const TileImage::ImageSource &imageSource, class MapViewController &mapViewController);

    // GPS現在位置マーカーを描画
    void drawGpsMarker(bool gpsTrackingEnabled);

private:
    M5GFX &display;
    const TileImage::Viewport &viewport;
    const TileImage::ImageSource &imageSource;
    class MapViewController &mapViewController;

    // Marker rendering constants
    static const uint16_t OUTER_CIRCLE_COLOR;
    static const uint16_t GOOD_ACCURACY_COLOR;  // HDOP < 3.0
    static const uint16_t POOR_ACCURACY_COLOR;  // HDOP >= 3.0
    static const int OUTER_RADIUS;
    static const int INNER_RADIUS;

    // HDOP thresholds
    static const float HDOP_GOOD_THRESHOLD;

    // Marker redraw caching (cache based on map redraw state, not GPS position)
    uint32_t lastMapDrawCount = 0;
    uint16_t lastMarkerColor = 0x0000;
    bool lastGpsTrackingEnabled = false;
    bool lastGpsHasFix = false;
};

#endif
