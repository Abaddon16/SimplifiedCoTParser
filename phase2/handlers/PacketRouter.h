#pragma once

#include <iosfwd>
#include <memory>
#include <string_view>
#include <vector>

#include "core/TelemetryPacket.h"
#include "PacketHandler.h"
/**
 * A moved-from router may only be destroyed or assigned to - the fallback is null at that point.
 */
class PacketRouter {
  public:
    PacketRouter(std::vector<std::unique_ptr<PacketHandler>> handlers, std::unique_ptr<PacketHandler> fallback);

    /**
     * Get a reference to the matching PacketHandler if one exists, or the fallback if one doesn't.
     * The reference is only valid so long as the router is still "alive".
     *
     * @param cot_type the cot type to match on
     * @return a reference to the first PacketHandler that accepts the given cot_type or the fallback
     */
    [[nodiscard]] const PacketHandler& select_handler(std::string_view cot_type) const;

    void handle_packet(const TelemetryPacket& packet, std::ostream& stream) const;

  private:
    std::vector<std::unique_ptr<PacketHandler>> handlers_;
    std::unique_ptr<PacketHandler> fallback_;
};
