#include <SD.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include "TileCacheManager.h"

static HTTPClient http;
static uint8_t http_buff[4096];

TileCacheManager::TileCacheManager(const char *ca) : caCert(ca), isDownloading_(false)
{
}

void TileCacheManager::mkdir_r(char *path)
{
    char *r = strrchr(path, '/');
    if (r)
    {
        *r = 0;
        if (SD.exists(path))
        {
            *r = '/';
            return;
        }
        *r = '/';
        char *p = strchr(&path[1], '/');
        while (p)
        {
            *p = 0;
            if (!SD.exists(path))
            {
                SD.mkdir(path);
            }
            *p = '/';
            p = strchr(p + 1, '/');
        }
    }
}

bool TileCacheManager::httpget(const char *url, const char *save_to)
{
    bool result = true;

    if (!WiFi.isConnected())
    {
        return false;
    }

    http.setReuse(true);
    http.begin(url, caCert);

    isDownloading_ = true;  // ダウンロード開始フラグ

    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK)
    {
        WiFiClient *stream = http.getStreamPtr();
        int data_size = http.getSize();
        int read_size = 0;

        File f = SD.open(save_to, FILE_WRITE);
        if (f)
        {
            while (http.connected() && read_size < data_size)
            {
                size_t sz = stream->available();
                if (sz > 0)
                {
                    int rd = stream->readBytes(http_buff, min(sz, sizeof(http_buff)));
                    read_size += rd;
                    f.write(http_buff, rd);
                }
                else
                {
                    delay(1);
                }
            }
            f.close();
        }
        else
        {
            result = false;
        }
    }
    else
    {
        result = false;
    }

    isDownloading_ = false;  // ダウンロード完了フラグクリア
    http.end();
    return result;
}

bool TileCacheManager::downloadAndSaveTile(const char *url, const char *save_to)
{
    // ディレクトリ構造を作成
    char path_copy[256];
    strncpy(path_copy, save_to, sizeof(path_copy) - 1);
    path_copy[sizeof(path_copy) - 1] = '\0';
    mkdir_r(path_copy);

    // ファイルをダウンロード
    return httpget(url, save_to);
}

bool TileCacheManager::isTileCached(const char *filepath)
{
    return SD.exists(filepath);
}

bool TileCacheManager::deleteCachedTile(const char *filepath)
{
    if (SD.exists(filepath))
    {
        SD.remove(filepath);
        return true;
    }
    return false;
}
