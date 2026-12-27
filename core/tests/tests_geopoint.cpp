#include <array>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <format>
#include <iostream>
#include <limits>
#include <string>

#include "core/GeoError.h"
#include "core/GeoPoint.h"

namespace {
    struct AcceptCase {
        const double lat, lon, hae;
    };
    struct ErrorCase {
        const double lat, lon, hae;
        const GeoError expected;
    };

    constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double INF = std::numeric_limits<double>::infinity();

    // not constexpr: std::nextafter is not constexpr in C++20
    const std::array invalid_cases{
        // lat just outside the range, and far outside
        ErrorCase{-91, 1, 2, GeoError::LatOutOfRange},
        ErrorCase{91, 1, 2, GeoError::LatOutOfRange},
        ErrorCase{std::nextafter(-90.0, -91.0), 1, 2, GeoError::LatOutOfRange},
        ErrorCase{std::nextafter(90.0, 91.0), 1, 2, GeoError::LatOutOfRange},
        ErrorCase{DBL_MAX, 1, 2, GeoError::LatOutOfRange},
        ErrorCase{-DBL_MAX, 1, 2, GeoError::LatOutOfRange},

        // lon just outside the range, and far outside
        ErrorCase{0, -181, 2, GeoError::LonOutOfRange},
        ErrorCase{0, 181, 2, GeoError::LonOutOfRange},
        ErrorCase{0, std::nextafter(-180.0, -181.0), 2, GeoError::LonOutOfRange},
        ErrorCase{0, std::nextafter(180.0, 181.0), 2, GeoError::LonOutOfRange},
        ErrorCase{0, DBL_MAX, 2, GeoError::LonOutOfRange},
        ErrorCase{0, -DBL_MAX, 2, GeoError::LonOutOfRange},

        // nan / inf must be rejected by the range checks (guards the "no DeMorgan" comment in GeoPoint.cpp)
        ErrorCase{NaN, 1, 2, GeoError::LatOutOfRange},
        ErrorCase{INF, 1, 2, GeoError::LatOutOfRange},
        ErrorCase{-INF, 1, 2, GeoError::LatOutOfRange},
        ErrorCase{0, NaN, 2, GeoError::LonOutOfRange},
        ErrorCase{0, INF, 2, GeoError::LonOutOfRange},
        ErrorCase{0, -INF, 2, GeoError::LonOutOfRange},

        // hae must be finite
        ErrorCase{0, 1, NaN, GeoError::HaeNotFinite},
        ErrorCase{0, 1, INF, GeoError::HaeNotFinite},
        ErrorCase{0, 1, -INF, GeoError::HaeNotFinite},

        // precedence: lat, then lon, then hae
        ErrorCase{91, 181, 2, GeoError::LatOutOfRange},
        ErrorCase{91, 1, NaN, GeoError::LatOutOfRange},
        ErrorCase{91, 181, NaN, GeoError::LatOutOfRange},
        ErrorCase{NaN, NaN, NaN, GeoError::LatOutOfRange},
        ErrorCase{0, 181, NaN, GeoError::LonOutOfRange},
        ErrorCase{0, NaN, INF, GeoError::LonOutOfRange},
    };

    const std::array valid_cases{
        // distinct value in every slot, so a swapped argument is caught
        AcceptCase{12.5, -34.25, 100.75},
        AcceptCase{-12.5, 34.25, -100.75},

        AcceptCase{0, 0, 0},

        // negative zero is in range and finite
        AcceptCase{-0.0, 1, 2},
        AcceptCase{2, -0.0, 1},
        AcceptCase{2, 1, -0.0},

        // exact edges, all four corners
        AcceptCase{90, 180, 0},
        AcceptCase{-90, 180, 0},
        AcceptCase{-90, -180, 0},
        AcceptCase{90, -180, 0},
        // one edge at a time, the other axis in the middle
        AcceptCase{90, 0, 5},
        AcceptCase{-90, 0, 5},
        AcceptCase{0, 180, 5},
        AcceptCase{0, -180, 5},

        // one step inside the edge: must not be rejected
        AcceptCase{std::nextafter(90.0, 0.0), 1, 2},
        AcceptCase{std::nextafter(-90.0, 0.0), 1, 2},
        AcceptCase{0, std::nextafter(180.0, 0.0), 2},
        AcceptCase{0, std::nextafter(-180.0, 0.0), 2},

        // hae: any finite value, including extremes and denormals
        AcceptCase{0, 1, 1e308},
        AcceptCase{0, 1, -1e308},
        AcceptCase{0, 1, DBL_MAX},
        AcceptCase{0, 1, -DBL_MAX},
        AcceptCase{0, 1, DBL_MIN},
        AcceptCase{0, 1, DBL_TRUE_MIN},
        AcceptCase{0, 1, -422.5},
    };

    int run_error_tests() {
        int failures = 0;
        for (const auto& [lat, lon, hae, expected] : invalid_cases) {
            if (const auto result = GeoPoint::create(lat, lon, hae); result.has_value()) {
                ++failures;
                std::cout << std::format("FAIL (errorCase): create({}, {}, {})\n\tExpected {}, got a GeoPoint\n", lat, lon, hae, to_string(expected));
            } else if (result.error() != expected) {
                ++failures;
                std::cout << std::format("FAIL (errorCase): create({}, {}, {})\n\tExpected {}, got {}\n", lat, lon, hae, to_string(expected), to_string(result.error()));
            }
        }
        return failures;
    }
    int run_valid_tests() {
        int failures = 0;
        for (const auto& [lat, lon, hae] : valid_cases) {
            const auto result = GeoPoint::create(lat, lon, hae);

            if (!result.has_value()) {
                ++failures;
                std::cout << std::format("FAIL (validCase): create({}, {}, {})\n\tExpected a GeoPoint, got {}\n", lat, lon, hae, to_string(result.error()));
                continue;
            }
            const GeoPoint& p = *result;
            std::string diff; // empty == no differences
            if (p.lat() != lat) diff += std::format("\tlat: expected {}, got {}\n", lat, p.lat());
            if (p.lon() != lon) diff += std::format("\tlon: expected {}, got {}\n", lon, p.lon());
            if (p.hae() != hae) diff += std::format("\thae: expected {}, got {}\n", hae, p.hae());

            if (!diff.empty()) {
                ++failures;
                std::cout << std::format("FAIL (validCase): create({}, {}, {})\n{}\n", lat, lon, hae, diff);
            }
        }
        return failures;
    }
} // namespace

int main() {
    const int failures = run_error_tests() + run_valid_tests();
    constexpr std::size_t tests_run = invalid_cases.size() + valid_cases.size();
    std::cout << std::format("[GeoPoint Tests] ({}) Tests run: {}, Failures: {}\n", failures == 0 ? "PASSED" : "FAILED", tests_run, failures);
    return failures == 0 ? 0 : 1;
}
