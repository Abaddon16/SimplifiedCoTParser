#pragma once

#include <iosfwd>
#include <string_view>

#include "core/TelemetryPacket.h"
#include "PacketHandler.h"

class HostileHandler final : public PacketHandler {
  public:
    static constexpr std::string_view HOSTILE_PREFIX = "a-h-";
    [[nodiscard]] bool accepts(std::string_view cot_type) const override;
    void handle(const TelemetryPacket& packet, std::ostream& stream) const override;
};
