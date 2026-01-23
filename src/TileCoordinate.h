#ifndef TILE_COORDINATE_H
#define TILE_COORDINATE_H

namespace TileCoordinate {
    // 緯度経度からタイル座標への変換
    void latLonToTile(double *x, double *y, double lat, double lon, int z);

    // タイル座標から緯度経度への変換
    void tileToLatLon(double *lat, double *lon, double x, double y, int z);
}

#endif
