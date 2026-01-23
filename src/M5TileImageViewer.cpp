#include <SD.h>
#include "M5TileImageViewer.h"

static const uint16_t NO_IMAGE_COLOR = BLUE;

void M5TileImageViewer::prepareCache(void)
{
    uint32_t tsz = imageSource.tileSize;
    spriteCache.createSprite(tileCache.numCaches * tsz, tsz);
    for (int i = 0; i < tileCache.numCaches; i++)
    {
        tileCache.values[i] = {int32_t(i * tsz), 0, tsz, tsz};
    }
}

bool M5TileImageViewer::loadImageToCache(TileImage::Rect dst, uint8_t level, int column, int row)
{
    isLoading_ = true;  // ローディング開始

    bool result = false;
    char url[256];
    char *filepath = url;

    imageSource.getImageUrl(url, sizeof(url), level, column, row);
    if (strncmp(url, "https://", 8) == 0)
    {
        filepath = url + 7;
        // キャッシュされていなければダウンロード
        if (!cacheManager.isTileCached(filepath))
        {
            if (willLoadImageCallback)
            {
                willLoadImageCallback(filepath, level, column, row);
            }
            cacheManager.downloadAndSaveTile(url, filepath);
        }
    }
    // SDカードから画像を読み込んで描画
    if (cacheManager.isTileCached(filepath))
    {
        if (willLoadImageCallback)
        {
            willLoadImageCallback(filepath, level, column, row);
        }
        spriteCache.fillRect(dst.x, dst.y, dst.w, dst.h, 0);
        if (strncmp(imageSource.imagesFmt, "png", 3) == 0)
        {
            spriteCache.drawPngFile(SD, filepath, dst.x, dst.y, dst.w, dst.h, 0, 0);
        }
        else if (strncmp(imageSource.imagesFmt, "jpg", 3) == 0)
        {
            spriteCache.drawJpgFile(SD, filepath, dst.x, dst.y, dst.w, dst.h, 0, 0);
        }
        result = true;
    }

    isLoading_ = false;
    return result;
}

void M5TileImageViewer::drawNoImage(TileImage::Rect rect)
{
    display.fillRect(rect.x, rect.y, rect.w, rect.h, NO_IMAGE_COLOR);
}

void M5TileImageViewer::drawCachedImage(TileImage::Point dst, TileImage::Rect src)
{
    uint16_t iw = spriteCache.width();
    uint16_t *fb = (uint16_t *)spriteCache.frameBuffer(16) + iw * src.y + src.x;
    bool oldSwapBytes = display.getSwapBytes();

    // Optimization: startWrite/endWrite to reduce bus acquisition overhead
    display.startWrite();
    display.setSwapBytes(false);
    display.setWindow(dst.x, dst.y, dst.x + src.w - 1, dst.y + src.h - 1);

    for (int i = 0; i < src.h; i++)
    {
        display.writePixels(fb, src.w);
        fb += iw;
    }

    display.setSwapBytes(oldSwapBytes);
    display.endWrite();
}
