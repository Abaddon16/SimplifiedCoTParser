#pragma once

#include <string_view>

enum class GeoError {
    LatOutOfRange,
    LonOutOfRange,
    HaeNotFinite
};

[[nodiscard]] constexpr std::string_view to_string(const GeoError e) noexcept {
    switch (e) {
        case GeoError::LatOutOfRange:
            return "LatOutOfRange";
        case GeoError::LonOutOfRange:
            return "LonOutOfRange";
        case GeoError::HaeNotFinite:
            return "HaeNotFinite";
    }
    return "unknown error";
}
