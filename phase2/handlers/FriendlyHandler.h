#pragma once

#include <iosfwd>
#include <string_view>

#include "core/TelemetryPacket.h"
#include "PacketHandler.h"

class FriendlyHandler final : public PacketHandler {
  public:
    static constexpr std::string_view FRIENDLY_PREFIX = "a-f-";

    [[nodiscard]] bool accepts(std::string_view cot_type) const override;

    void handle(const TelemetryPacket& packet, std::ostream& stream) const override;
};
