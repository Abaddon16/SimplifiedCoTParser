#pragma once

#include <string_view>

#include "ParseError.h"
#include "Result.h"
#include "TelemetryPacket.h"

/**
 * Parses the packet in "wire order"/left-to-right through the string. Errors are reported as such.
 * @param raw_line the packet to be parsed
 * @return the TelemetryPacket, or the relevant ParseError
 */
[[nodiscard]] Result<TelemetryPacket, ParseError> parse_packet(std::string_view raw_line);
