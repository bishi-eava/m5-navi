#ifndef M5TILEIMAGEVIEWER_H
#define M5TILEIMAGEVIEWER_H

#include <Arduino.h>
#include <M5GFX.h>
#include "TileImage.h"
#include "TileCacheManager.h"

class M5TileImageViewer : public TileImage::Viewer
{
public:
    void (*willLoadImageCallback)(const char *path, uint8_t level, int col, int row);
    M5Canvas spriteCache;
    M5GFX &display;
    TileCacheManager cacheManager;
    M5TileImageViewer(M5GFX &display, TileImage::ImageSource &imgsrc, int numCaches = 28, const char *ca = NULL)
        : TileImage::Viewer(imgsrc, numCaches), spriteCache(&display), display(display), willLoadImageCallback(NULL), cacheManager(ca), isLoading_(false){};
    void prepareCache(void);
    bool loadImageToCache(TileImage::Rect dst, uint8_t level, int column, int row);
    void drawNoImage(TileImage::Rect rect);
    void drawCachedImage(TileImage::Point dst, TileImage::Rect src);

    // ダウンロード状態を取得
    bool isDownloading() const {
        return isLoading_ || cacheManager.isDownloading();
    }

private:
    mutable bool isLoading_;  // タイルローディング中フラグ（ダウンロード+読み込み+デコード+描画）
};

#endif
