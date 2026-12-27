#include "TelemetryPacket.h"

#include <string_view>

#include "GeoPoint.h"
#include "ParseError.h"

namespace {
    constexpr int MAX_STALE_SEC = 86400;
    constexpr int MIN_STALE_SEC = 1;
} // namespace

Result<TelemetryPacket, ParseError> TelemetryPacket::create(const std::string_view uid, const std::string_view cot_type, const GeoPoint& position, const int stale_sec) {
    if (uid.empty() || cot_type.empty()) return ParseError::EmptyField;
    if (stale_sec < MIN_STALE_SEC || stale_sec > MAX_STALE_SEC) return ParseError::StaleOutOfRange;
    return TelemetryPacket(uid, cot_type, position, stale_sec);
}
