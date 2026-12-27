#include "GeoPoint.h"

#include <cmath>

namespace {
    constexpr double MAX_LAT = 90.0;
    constexpr double MAX_LON = 180.0;
} // namespace

Result<GeoPoint, GeoError> GeoPoint::create(const double lat, const double lon, const double hae) {
    // don't optimize these if statements with DeMorgan's Law - this logic prevents NaN values from getting in
    if (!(lat >= -MAX_LAT && lat <= MAX_LAT)) return GeoError::LatOutOfRange;
    if (!(lon >= -MAX_LON && lon <= MAX_LON)) return GeoError::LonOutOfRange;
    if (!std::isfinite(hae)) return GeoError::HaeNotFinite;
    return GeoPoint(lat, lon, hae);
}
