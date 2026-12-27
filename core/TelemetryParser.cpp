#include "TelemetryParser.h"

#include <algorithm>
#include <charconv>
#include <concepts>
#include <optional>
#include <string_view>
#include <system_error>
#include <type_traits>

#include "GeoPoint.h"
#include "ParseError.h"
#include "Result.h"

namespace {
    constexpr char DELIMITER = '|';
    constexpr int DELIM_COUNT = 5;

    [[nodiscard]] std::string_view next_token(std::string_view& remaining) {
        const auto pos = remaining.find(DELIMITER);
        std::string_view token{};
        if (pos == std::string_view::npos) {
            token = remaining;
            remaining = {};
        } else {
            token = remaining.substr(0, pos);
            remaining.remove_prefix(pos + 1);
        }
        return token; // false-positive: returns a view of the caller's buffer, not of the local variable
    }

    template <typename T>
        requires((std::integral<T> && !std::is_same_v<T, bool>) || std::floating_point<T>)
    [[nodiscard]] std::optional<T> to_number(const std::string_view token) {
        const auto start = token.data();
        const auto end = start + token.size();
        T val{};
        if (const auto result = std::from_chars(start, end, val); result.ec != std::errc{} || result.ptr != end)
            return std::nullopt;
        return val;
    }
} // namespace

Result<TelemetryPacket, ParseError> parse_packet(std::string_view raw_line) {
    if (const auto delim_count = std::ranges::count(raw_line, DELIMITER); delim_count != DELIM_COUNT) { return ParseError::WrongFieldCount; }
    const auto uid = next_token(raw_line);
    const auto cot_type = next_token(raw_line);
    const auto lat_str = next_token(raw_line);
    const auto lon_str = next_token(raw_line);
    const auto hae_str = next_token(raw_line);
    const auto stale_sec_str = next_token(raw_line);
    if (uid.empty() || cot_type.empty() || lat_str.empty() || lon_str.empty() || hae_str.empty() || stale_sec_str.empty())
        return ParseError::EmptyField;
    const auto lat = to_number<double>(lat_str);
    const auto lon = to_number<double>(lon_str);
    const auto hae = to_number<double>(hae_str);
    const auto stale_sec = to_number<int>(stale_sec_str);
    if (!lat || !lon || !hae || !stale_sec) return ParseError::BadNumber;
    const auto position = GeoPoint::create(*lat, *lon, *hae);
    if (!position.has_value()) return ParseError::InvalidPosition;
    return TelemetryPacket::create(uid, cot_type, *position, *stale_sec);
}
