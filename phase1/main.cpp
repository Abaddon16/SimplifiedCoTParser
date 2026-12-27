#include <format>
#include <iostream>
#include <string>

#include "core/ParseError.h"
#include "core/TelemetryPacket.h"
#include "core/TelemetryParser.h"

namespace {
    void print_valid(const TelemetryPacket& packet) {
        std::cout << std::format("VALID -> UID: {}, Type: {}, Pos: ({}, {}, {}m), Stale: {}s\n", packet.uid(), packet.cot_type(), packet.position().lat(), packet.position().lon(), packet.position().hae(), packet.stale_sec());
    }

    void print_error(const ParseError& error) {
        std::cout << std::format("INVALID -> {}\n", to_string(error));
    }
} // namespace

int main() {
    std::string line;
    while (std::getline(std::cin, line)) {
        if (const auto result = parse_packet(line); result.has_value()) {
            print_valid(*result);
        } else {
            print_error(result.error());
        }
    } // `line` is reused on the next iteration, so the packet must be done being used by here
}
