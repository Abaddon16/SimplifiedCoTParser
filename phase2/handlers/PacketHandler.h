#pragma once

#include <iosfwd>
#include <string_view>

#include "core/TelemetryPacket.h"

class PacketHandler {
  public:
    PacketHandler() = default;

    virtual ~PacketHandler() = default;

    [[nodiscard]] virtual bool accepts(std::string_view cot_type) const = 0;

    // borrows the packet and stream, and must not keep any views or references after return
    virtual void handle(const TelemetryPacket& packet, std::ostream& stream) const = 0;

    // prevent unwanted/problematic copy and copy assignment operations.
    // prevents slicing off the derived class details/innards. Partial copies are no longer possible with this.
    PacketHandler(const PacketHandler&) = delete;

    PacketHandler& operator=(const PacketHandler&) = delete;
};
