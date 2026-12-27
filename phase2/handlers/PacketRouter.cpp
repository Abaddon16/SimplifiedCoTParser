#include "PacketRouter.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <ostream>
#include <string_view>
#include <utility>
#include <vector>

#include "core/TelemetryPacket.h"
#include "PacketHandler.h"

PacketRouter::PacketRouter(std::vector<std::unique_ptr<PacketHandler>> handlers,
                           std::unique_ptr<PacketHandler> fallback) : handlers_{std::move(handlers)},
                                                                      fallback_{std::move(fallback)} {
    if (fallback_ == nullptr) {
        std::fputs("PacketRouter: fallback handler must not be null\n", stderr);
        std::abort();
    }
}

const PacketHandler& PacketRouter::select_handler(const std::string_view cot_type) const {
    for (const auto& p : handlers_)
        if (p->accepts(cot_type)) return *p;
    return *fallback_;
}

void PacketRouter::handle_packet(const TelemetryPacket& packet, std::ostream& stream) const { select_handler(packet.cot_type()).handle(packet, stream); }
