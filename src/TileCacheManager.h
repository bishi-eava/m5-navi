#ifndef TILE_CACHE_MANAGER_H
#define TILE_CACHE_MANAGER_H

#include <Arduino.h>

class TileCacheManager
{
public:
    TileCacheManager(const char *ca = NULL);

    // タイルをSDカードにダウンロードして保存
    // url: HTTPまたはHTTPSのダウンロードURL
    // save_to: SDカードの保存先パス
    // 戻り値: 成功時true、失敗時false
    bool downloadAndSaveTile(const char *url, const char *save_to);

    // ファイルがSDカード上に存在するかチェック
    bool isTileCached(const char *filepath);

    // SDカードにキャッシュされたタイルを削除
    bool deleteCachedTile(const char *filepath);

    // ダウンロード状態を取得
    bool isDownloading() const { return isDownloading_; }

private:
    const char *caCert;
    bool isDownloading_;  // ダウンロード中フラグ

    // ディレクトリ構造を再帰的に作成
    void mkdir_r(char *path);

    // HTTPで単一のファイルをダウンロード
    bool httpget(const char *url, const char *save_to);
};

#endif
