#pragma once

#include "GeoError.h"
#include "Result.h"

class GeoPoint {
  public:
    [[nodiscard]] static Result<GeoPoint, GeoError> create(double lat, double lon, double hae);

    [[nodiscard]] double lat() const noexcept { return lat_; }
    [[nodiscard]] double lon() const noexcept { return lon_; }
    [[nodiscard]] double hae() const noexcept { return hae_; }

    friend bool operator==(const GeoPoint&, const GeoPoint&) = default;

  private:
    GeoPoint(const double lat, const double lon, const double hae) : lat_{lat}, lon_{lon}, hae_{hae} {}

    double lat_, lon_, hae_;
};
