#pragma once

#include <iosfwd>
#include <string_view>

#include "core/TelemetryPacket.h"
#include "PacketHandler.h"

class UnknownHandler final : public PacketHandler {
  public:
    [[nodiscard]] bool accepts(std::string_view cot_type) const override;
    void handle(const TelemetryPacket& packet, std::ostream& stream) const override;
};
