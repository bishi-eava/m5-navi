#include <math.h>
#include "TileCoordinate.h"

namespace TileCoordinate {

void tileToLatLon(double *lat, double *lon, double x, double y, int z)
{
    double zz = pow(2.0, z);
    *lon = (x / zz) * 360.0 - 180.0;
    double mapy = (y / zz) * 2.0 * M_PI - M_PI;
    *lat = 2.0 * atan(pow(M_E, -mapy)) * 180.0 / M_PI - 90.0;
}

void latLonToTile(double *x, double *y, double lat, double lon, int z)
{
    double zz = pow(2.0, z);
    *x = ((lon / 180.0 + 1) * zz / 2.0);
    *y = (((-log(tan((45.0 + lat / 2.0) * M_PI / 180.0)) + M_PI) * zz / (2.0 * M_PI)));
}

}
