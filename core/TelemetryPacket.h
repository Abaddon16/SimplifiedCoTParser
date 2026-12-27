#pragma once

#include <string_view>

#include "GeoPoint.h"
#include "ParseError.h"
#include "Result.h"

/**
 * - uid() and cot_type() are views, not copies, of the original buffers and are valid until those are altered/destroyed.
 * - Caller must keep the buffers alive as long as the packet is needed, and copy the text into a std::string if they need it longer.
 * - position() and stale_sec() are copies and unaffected.
 *
 * - create(uid, cot_type, position, stale_sec) is the only way to create a packet, so uid & cot_type are always non-empty and stale_sec is within [1, 86400].
 */
class TelemetryPacket {
  public:
    friend bool operator==(const TelemetryPacket&, const TelemetryPacket&) = default;
    [[nodiscard]] static Result<TelemetryPacket, ParseError> create(std::string_view uid, std::string_view cot_type, const GeoPoint& position, int stale_sec);

    [[nodiscard]] std::string_view uid() const noexcept { return uid_; }
    [[nodiscard]] std::string_view cot_type() const noexcept { return cot_type_; }
    [[nodiscard]] GeoPoint position() const noexcept { return position_; }
    [[nodiscard]] int stale_sec() const noexcept { return stale_sec_; }

  private:
    TelemetryPacket(const std::string_view uid, const std::string_view cot_type, const GeoPoint& position, const int stale_sec) noexcept : uid_{uid}, cot_type_{cot_type}, position_{position}, stale_sec_{stale_sec} {}

    std::string_view uid_;
    std::string_view cot_type_;
    GeoPoint position_;
    int stale_sec_;
};
