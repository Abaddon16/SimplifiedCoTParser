#include <array>
#include <format>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

#include "core/TelemetryParser.h"
#include "phase2/handlers/FriendlyHandler.h"
#include "phase2/handlers/HostileHandler.h"
#include "phase2/handlers/PacketHandler.h"
#include "phase2/handlers/PacketRouter.h"
#include "phase2/handlers/UnknownHandler.h"

namespace {
    /**
     * @return a new PacketRouter with the default Friendly/Hostile handlers installed, and the UnknownHandler as the fallback.
     */
    PacketRouter make_router() {
        std::vector<std::unique_ptr<PacketHandler>> handlers{};
        handlers.push_back(std::make_unique<FriendlyHandler>());
        handlers.push_back(std::make_unique<HostileHandler>());

        return PacketRouter{std::move(handlers), std::make_unique<UnknownHandler>()};
    }
} // namespace

int main() {
    constexpr std::array inputs{
        "uid1|a-f-x-b|1|1|1|1",
        "uid2|a-h-x-b|2|2|2|2",
        "uid3|a-q-x-b|3|3|3|3",
        "uid4|b-f-x-b|4|4|4|4",
        "uid5|a-f-x-b|999|999|999|999",
    };

    const auto router = make_router();

    for (const auto& s : inputs) {
        const auto result = parse_packet(s);
        if (!result.has_value()) {
            std::cout << std::format("INVALID PARSE: {}\n", to_string(result.error()));
            continue;
        }
        router.select_handler(result->cot_type()).handle(*result, std::cout);
    }
}
