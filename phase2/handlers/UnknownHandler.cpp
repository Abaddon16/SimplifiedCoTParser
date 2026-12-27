#include "UnknownHandler.h"

#include <format>
#include <ostream> // IWYU pragma: keep - operator<< on std::ostream
#include <string_view>

#include "core/TelemetryPacket.h"

void UnknownHandler::handle(const TelemetryPacket& packet, std::ostream& stream) const {
    stream << std::format("UNKNOWN -> UID: {}, Type: {}, Pos: ({}, {}, {}m), Stale: {}s\n",
                          packet.uid(), packet.cot_type(), packet.position().lat(), packet.position().lon(), packet.position().hae(), packet.stale_sec());
}

bool UnknownHandler::accepts(std::string_view) const {
    return true;
}
