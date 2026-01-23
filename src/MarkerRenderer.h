#ifndef MARKER_RENDERER_H
#define MARKER_RENDERER_H

#include <Arduino.h>
#include <M5GFX.h>
#include "TileImage.h"

class MarkerRenderer
{
public:
    MarkerRenderer(M5GFX &display, const TileImage::Viewport &viewport, const TileImage::ImageSource &imageSource);

    // GPS現在位置マーカーを描画
    void drawGpsMarker();

private:
    M5GFX &display;
    const TileImage::Viewport &viewport;
    const TileImage::ImageSource &imageSource;

    // Marker rendering constants
    static const uint16_t OUTER_CIRCLE_COLOR;
    static const uint16_t GOOD_ACCURACY_COLOR;  // HDOP < 3.0
    static const uint16_t POOR_ACCURACY_COLOR;  // HDOP >= 3.0
    static const int OUTER_RADIUS;
    static const int INNER_RADIUS;

    // HDOP thresholds
    static const float HDOP_GOOD_THRESHOLD;

    // Marker position caching for optimization (cache based on GPS tile coordinates, not screen coordinates)
    double lastTileX = -9999.0;
    double lastTileY = -9999.0;
    bool lastMarkerVisible = false;
    uint16_t lastMarkerColor = 0x0000;
};

#endif
