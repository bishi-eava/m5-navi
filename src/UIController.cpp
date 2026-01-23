#include <M5Unified.h>
#include "UIController.h"
#include "gps_receiver.h"

// Zoom Slider constants
const int UIController::SLIDER_X = 300;
const int UIController::SLIDER_WIDTH = 20;
const int UIController::SLIDER_TRACK_TOP = 10;
const int UIController::SLIDER_TRACK_HEIGHT = 212;
const int UIController::SLIDER_THUMB_SIZE = 8;

const uint8_t UIController::allowedZoomLevels[] = {7, 8, 12, 14, 16};
const int UIController::numZoomLevels = sizeof(allowedZoomLevels) / sizeof(allowedZoomLevels[0]);

UIController::UIController(M5GFX &disp)
    : display(disp), isSliderActive_(false), sliderPosition(0.0f),
      lastReportedZoomLevel(allowedZoomLevels[0]), gpsTrackingEnabled(true),
      lastUserActionMs(0), isDragging_(false), lastTouchX(0), lastTouchY(0),
      panDeltaX(0), panDeltaY(0)
{
}

bool UIController::handleTouchInput(int touch_detail)
{
    bool needsRedraw = false;

    if (touch_detail < 0 || !M5.Touch.isEnabled())
        return false;

    auto t = M5.Touch.getDetail(touch_detail);

    // Slider region
    if (t.base_x >= SLIDER_X && t.base_x < SLIDER_X + SLIDER_WIDTH)
    {
        if (t.isPressed() || t.isHolding() || t.isFlicking())
        {
            handleSliderInput(t.y, true, false);
            needsRedraw = true;
        }
        else if (t.wasReleased())
        {
            isSliderActive_ = false;
            handleSliderInput(t.y, false, true);
        }
    }
    // Button region (bottom bar)
    else if (t.y >= display.height() - 8)
    {
        if (t.wasReleased())
        {
            handleButtonInput(t.x, t.y);
            needsRedraw = true;
        }
    }
    // Map dragging region (outside slider, above status bar)
    else if (t.x < SLIDER_X && t.y < display.height() - 8)
    {
        if (t.isFlicking() || t.wasFlickStart())
        {
            // Start dragging
            isDragging_ = true;
            panDeltaX = t.deltaX();
            panDeltaY = t.deltaY();
            gpsTrackingEnabled = false;  // Disable GPS tracking during drag
            lastUserActionMs = millis();
            needsRedraw = true;
        }
        else if (t.wasReleased())
        {
            isDragging_ = false;
        }
    }

    return needsRedraw;
}

void UIController::handleSliderInput(int touch_y, bool isPressed, bool wasReleased)
{
    if (isPressed)
    {
        // Play beep only on initial touch start (when isSliderActive_ transitions from false to true)
        if (!isSliderActive_)
        {
            M5.Speaker.tone(440, 50);  // Play 440Hz beep for 50ms
        }

        isSliderActive_ = true;
        // Calculate slider position from touch Y coordinate
        int relativeY = touch_y - SLIDER_TRACK_TOP;
        float position = (float)relativeY / SLIDER_TRACK_HEIGHT;
        sliderPosition = constrain(position, 0.0f, 1.0f);

        // Snap to nearest zoom level tick mark during drag
        int nearestIndex = (int)round(sliderPosition * (numZoomLevels - 1));
        nearestIndex = constrain(nearestIndex, 0, numZoomLevels - 1);
        sliderPosition = (float)nearestIndex / (numZoomLevels - 1);

        lastUserActionMs = millis();
    }
    else if (wasReleased)
    {
        isSliderActive_ = false;
    }
}

void UIController::handleButtonInput(int touch_x, int touch_y)
{
    // GPS toggle button (left third of screen)
    if (touch_x < display.width() / 3)
    {
        M5.Speaker.tone(440, 50);  // Play beep on GPS button tap
        gpsTrackingEnabled = !gpsTrackingEnabled;
        lastUserActionMs = millis();
    }
}

void UIController::draw(bool wifiConnected)
{
    drawZoomSlider();
    printTouchLabel(wifiConnected);
}

void UIController::drawZoomSlider()
{
    // Slider background
    display.fillRect(SLIDER_X, 0, SLIDER_WIDTH, display.height(), 0x4208);

    // Slider track
    display.drawLine(SLIDER_X + SLIDER_WIDTH / 2, SLIDER_TRACK_TOP,
                     SLIDER_X + SLIDER_WIDTH / 2, SLIDER_TRACK_TOP + SLIDER_TRACK_HEIGHT,
                     0xFFFF);

    // Tick marks for each zoom level
    for (int i = 0; i < numZoomLevels; i++)
    {
        int tickY = SLIDER_TRACK_TOP + (SLIDER_TRACK_HEIGHT * i) / (numZoomLevels - 1);
        display.drawLine(SLIDER_X + 5, tickY, SLIDER_X + SLIDER_WIDTH - 5, tickY, 0xFFFF);
    }

    // Slider thumb (thumb position based on sliderPosition)
    int thumbY = SLIDER_TRACK_TOP + (int)(sliderPosition * SLIDER_TRACK_HEIGHT) - SLIDER_THUMB_SIZE / 2;
    display.fillRect(SLIDER_X + 2, thumbY, SLIDER_WIDTH - 4, SLIDER_THUMB_SIZE, 0xFFFF);
}

// WiFi状態インジケーター描画（シンプルな扇形）
void UIController::drawWiFiIndicator(int baseX, int baseY, bool isConnected)
{
    // アイコンの中心座標（扇形の頂点は下部）
    const int cx = baseX + 0;
    const int cy = baseY + 7;

    // 上向き扇形の角度範囲（90度±45度）
    const float startAngle = 225.0f;
    const float endAngle = 315.0f;

    // 半径
    const int radius = 10;

    // 背景クリア（8x8ピクセル）
    display.fillRect(baseX, baseY, 8, 8, 0x4208);

    if (!isConnected) {
        // 未接続: 白い枠線のみの扇形
        display.drawArc(cx, cy, radius, radius - 0, startAngle, endAngle, 0xFFFF);
        display.drawLine(cx, cy, cx + (int)(radius * cos(radians(startAngle))), cy + (int)(radius * sin(radians(startAngle))), 0xFFFF);
        display.drawLine(cx, cy, cx + (int)(radius * cos(radians(endAngle))), cy + (int)(radius * sin(radians(endAngle))), 0xFFFF);
    } else {
        // 接続中: 白い塗りつぶし扇形
        display.fillArc(cx, cy, radius, 0, startAngle, endAngle, 0xFFFF);
    }
}

void UIController::printTouchLabel(bool wifiConnected)
{
    // GPS status display at bottom
    // Clear the status bar area first
    display.fillRect(0, display.height() - 8, display.width() - SLIDER_WIDTH, 8, 0x0000);

    display.setTextSize(1);
    display.setTextColor(0xFFFF, 0x0000);
    display.setCursor(0, display.height() - 8 + 1);

    // gpsHasFix()が既にタイムアウトを考慮しているため、単純なチェック
    if (!gpsHasFix())
    {
        display.print("GPS:NoFix");
    }
    else if (gpsTrackingEnabled)
    {
        display.print("GPS:ON");
    }
    else
    {
        display.print("GPS:OFF");
    }

    // Draw WiFi indicator (also called independently from main.cpp for immediate updates)
    int iconX = display.width() - SLIDER_WIDTH + 10;  // スライダーの左10px
    int iconY = display.height() - 10;
    drawWiFiIndicator(iconX, iconY, wifiConnected);
}

uint8_t UIController::getZoomLevelFromSlider()
{
    // Map slider position to nearest zoom level
    int index = (int)round(sliderPosition * (numZoomLevels - 1));
    index = constrain(index, 0, numZoomLevels - 1);
    return allowedZoomLevels[index];
}

uint8_t UIController::getCurrentZoomLevel() const
{
    return allowedZoomLevels[constrain((int)round(sliderPosition * (numZoomLevels - 1)), 0, numZoomLevels - 1)];
}

bool UIController::hasZoomLevelChanged()
{
    uint8_t currentZoom = getCurrentZoomLevel();
    if (currentZoom != lastReportedZoomLevel)
    {
        lastReportedZoomLevel = currentZoom;
        return true;
    }
    return false;
}

uint8_t UIController::getNextZoomLevel(uint8_t currentLevel)
{
    for (int i = 0; i < numZoomLevels - 1; i++)
    {
        if (allowedZoomLevels[i] == currentLevel)
            return allowedZoomLevels[i + 1];
    }
    return currentLevel;
}

uint8_t UIController::getPrevZoomLevel(uint8_t currentLevel)
{
    for (int i = 1; i < numZoomLevels; i++)
    {
        if (allowedZoomLevels[i] == currentLevel)
            return allowedZoomLevels[i - 1];
    }
    return currentLevel;
}
