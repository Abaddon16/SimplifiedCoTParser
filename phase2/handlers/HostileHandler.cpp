#include "HostileHandler.h"

#include <format>
#include <ostream> // IWYU pragma: keep - operator<< on std::ostream
#include <string_view>

#include "core/TelemetryPacket.h"

void HostileHandler::handle(const TelemetryPacket& packet, std::ostream& stream) const {
    stream << std::format("HOSTILE -> UID: {}, Type: {}, Pos: ({}, {}, {}m), Stale: {}s\n",
                          packet.uid(), packet.cot_type(), packet.position().lat(), packet.position().lon(),
                          packet.position().hae(), packet.stale_sec());
}

bool HostileHandler::accepts(const std::string_view cot_type) const { return cot_type.starts_with(HOSTILE_PREFIX); }
