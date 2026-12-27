#include <array>
#include <cstddef>
#include <format>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/GeoPoint.h"
#include "core/TelemetryPacket.h"
#include "phase2/handlers/FriendlyHandler.h"
#include "phase2/handlers/HostileHandler.h"
#include "phase2/handlers/PacketHandler.h"
#include "phase2/handlers/PacketRouter.h"
#include "phase2/handlers/UnknownHandler.h"

namespace {
    const auto friendly_handler = FriendlyHandler{};
    const auto hostile_handler = HostileHandler{};
    const auto unknown_handler = UnknownHandler{};

    struct TypeCheck {
        const std::string_view name;
        const bool actual;
        const bool expected;
    };

    constexpr std::array type_checks{
        TypeCheck{"PacketHandler has virtual destructor", std::has_virtual_destructor_v<PacketHandler>, true},
        TypeCheck{"PacketHandler is abstract", std::is_abstract_v<PacketHandler>, true},
        TypeCheck{"PacketRouter is copy constructible", std::is_copy_constructible_v<PacketRouter>, false},
        TypeCheck{"PacketRouter is copy assignable", std::is_copy_assignable_v<PacketRouter>, false},
        TypeCheck{"PacketRouter is movable", std::is_move_constructible_v<PacketRouter>, true}};

    int run_type_tests() {
        int fails = 0;
        for (const auto& [name, actual, expected] : type_checks) {
            if (actual != expected) {
                ++fails;
                std::cout << std::format("FAIL (typeCheck): {}, expected {} got {}\n", name, expected, actual);
            }
        }
        return fails;
    }

    struct AcceptCase {
        const std::string_view type;
        const bool friendly;
        const bool hostile;
    };

    constexpr std::array accepted_cases{
        // friendly
        AcceptCase{"a-f-G-U-C", true, false},
        AcceptCase{"a-f-", true, false},

        // hostile
        AcceptCase{"a-h-A-M-F", false, true},
        AcceptCase{"a-h-", false, true},

        // unknown
        AcceptCase{"a-u-S-X", false, false},
        AcceptCase{"a-u-G", false, false},
        AcceptCase{"a-f", false, false},
        AcceptCase{"a-h", false, false},
        AcceptCase{"a-fx-", false, false},
        AcceptCase{"", false, false},
        AcceptCase{"A-F-G", false, false},
        AcceptCase{"b-f-x", false, false},
        AcceptCase{" a-f-", false, false},
        AcceptCase{"f-a", false, false},
        AcceptCase{"a-", false, false}};

    int run_accepted_case_tests() {
        int fails = 0;
        for (const auto& [type, friendly, hostile] : accepted_cases) {
            bool failed = false;
            const bool matches_friendly = friendly_handler.accepts(type);
            const bool matches_hostile = hostile_handler.accepts(type);
            if (matches_friendly != friendly) {
                failed = true;
                std::cout << std::format("FAIL (acceptCase): {}\n\tFriendlyHandler: Expected {} got {}\n", type,
                                         friendly, matches_friendly);
            }
            if (matches_hostile != hostile) {
                failed = true;
                std::cout << std::format("FAIL (acceptCase): {}\n\tHostileHandler: Expected {} got {}\n", type, hostile,
                                         matches_hostile);
            }
            if (!unknown_handler.accepts(type)) {
                failed = true;
                std::cout << std::format("FAIL (acceptCase): {}\n\tUnknownHandler: Fallback didn't accept\n", type);
            }
            if (failed) ++fails;
        }
        return fails;
    }

    const auto point = *GeoPoint::create(21, 22, 23);

    TelemetryPacket make_packet(const std::string_view uid, const std::string_view type) { return *TelemetryPacket::create(uid, type, point, 24); }

    struct HandlerCase {
        const std::string_view name;
        const TelemetryPacket packet;
        const PacketHandler* const handler;
        const std::string_view expected;
    };

    const std::array handler_cases{
        HandlerCase{
            "FriendlyHandler", make_packet("f1", "a-f-G-U-C"), &friendly_handler,
            "FRIENDLY -> UID: f1, Type: a-f-G-U-C, Pos: (21, 22, 23m), Stale: 24s\n"},
        HandlerCase{
            "HostileHandler", make_packet("h1", "a-h-G-U-C"), &hostile_handler,
            "HOSTILE -> UID: h1, Type: a-h-G-U-C, Pos: (21, 22, 23m), Stale: 24s\n"},
        HandlerCase{
            "UnknownHandler", make_packet("u1", "a-n-G-U-C"), &unknown_handler,
            "UNKNOWN -> UID: u1, Type: a-n-G-U-C, Pos: (21, 22, 23m), Stale: 24s\n"},
    };
    // this method is white-space sensitive, including new-lines. Output *must* exactly match or it will fail, and sometimes seemingly invisibly.
    int run_handler_tests() {
        int fails = 0;
        for (const auto& [name, packet, handler, expected] : handler_cases) {
            std::ostringstream stream;
            handler->handle(packet, stream);
            const auto out = stream.str();
            if (out != expected) {
                ++fails;
                std::cout << std::format("FAIL (handlerCase): {}\n\tExpected: {}\n\tGot: {}\n", name, expected, out);
            }
        }
        return fails;
    }

    struct Counter {
        int accepts_calls = 0;
        int handle_calls = 0;
        int destroyed_calls = 0;

        friend bool operator==(const Counter&, const Counter&) = default;
    };

    class SpyHandler final : public PacketHandler {
      public:
        [[nodiscard]] bool accepts(std::string_view) const override {
            counter_.accepts_calls++;
            return accept_answer_;
        }

        void handle(const TelemetryPacket&, std::ostream&) const override { counter_.handle_calls++; }

        SpyHandler(Counter& counter, const bool accept_answer) : counter_{counter}, accept_answer_{accept_answer} {}

        ~SpyHandler() override { counter_.destroyed_calls++; }

      private:
        Counter& counter_;
        bool accept_answer_;
    };

    struct SpyDef {
        Counter& counter;
        const bool answer;
    };

    PacketRouter make_router(std::initializer_list<SpyDef> spy_defs, Counter& fallback) {
        std::vector<std::unique_ptr<PacketHandler>> handlers;
        for (const auto& [counter, answer] : spy_defs) handlers.push_back(std::make_unique<SpyHandler>(counter, answer));
        return PacketRouter{std::move(handlers), std::make_unique<SpyHandler>(fallback, true)};
    }

    void run_router(const PacketRouter& router) {
        std::ostringstream discard;
        router.handle_packet(make_packet("uid", "a-f-G-U-C"), discard);
    }

    int compare(const std::string_view scenario, const std::string_view spy, const Counter& actual,
                const Counter& expected) {
        if (actual == expected) return 0;
        const auto expected_str = std::format("{{accepts={}, handle={}, destroyed={}}}", expected.accepts_calls,
                                              expected.handle_calls, expected.destroyed_calls);
        const auto actual_str = std::format("{{accepts={}, handle={}, destroyed={}}}", actual.accepts_calls,
                                            actual.handle_calls, actual.destroyed_calls);
        std::cout << std::format("FAIL (spy: {}): {}\n\tExpected {}, got {}\n", scenario, spy, expected_str,
                                 actual_str);
        return 1;
    }

    // first wins
    int spy_test_1() {
        int fails = 0;
        Counter a, b, fallback;
        const PacketRouter router = make_router({{a, true}, {b, true}}, fallback);
        run_router(router);

        fails += compare("first wins", "a", a, {1, 1, 0}) +
                 compare("first wins", "b", b, {0, 0, 0}) +
                 compare("first wins", "fallback", fallback, {0, 0, 0});
        return fails == 0 ? 0 : 1;
    }

    // first wins, take 2
    int spy_test_2() {
        int fails = 0;
        Counter a, b, fallback;
        const PacketRouter router = make_router({{b, true}, {a, true}}, fallback);
        run_router(router);

        fails += compare("first wins, order swapped", "a", a, {0, 0, 0}) +
                 compare("first wins, order swapped", "b", b, {1, 1, 0}) +
                 compare("first wins, order swapped", "fallback", fallback, {0, 0, 0});
        return fails == 0 ? 0 : 1;
    }

    // first accepting wins
    int spy_test_3() {
        int fails = 0;
        Counter a, b, fallback;
        const PacketRouter router = make_router({{a, false}, {b, true}}, fallback);
        run_router(router);

        fails += compare("first accept wins", "a", a, {1, 0, 0}) +
                 compare("first accept wins", "b", b, {1, 1, 0}) +
                 compare("first accept wins", "fallback", fallback, {0, 0, 0});
        return fails == 0 ? 0 : 1;
    }

    // fallback through multiple handlers
    int spy_test_4() {
        int fails = 0;
        Counter a, b, fallback;
        const PacketRouter router = make_router({{a, false}, {b, false}}, fallback);
        run_router(router);

        fails += compare("fallback wins", "a", a, {1, 0, 0}) +
                 compare("fallback wins", "b", b, {1, 0, 0}) +
                 compare("fallback wins", "fallback", fallback, {0, 1, 0});
        return fails == 0 ? 0 : 1;
    }

    // fallback on an empty handler list
    int spy_test_5() {
        int fails = 0;
        Counter fallback;
        const PacketRouter router = make_router({}, fallback);
        run_router(router);

        fails += compare("fallback through empty handlers", "fallback", fallback, {0, 1, 0});
        return fails == 0 ? 0 : 1;
    }

    constexpr std::array spy_tests{spy_test_1, spy_test_2, spy_test_3, spy_test_4, spy_test_5};
} // namespace

int main() {
    int failures = run_type_tests() + run_accepted_case_tests() + run_handler_tests();
    for (const auto& test : spy_tests) failures += test();
    constexpr std::size_t tests_run = type_checks.size() + accepted_cases.size() + handler_cases.size() + spy_tests.size();
    std::cout << std::format("[Handler Tests] ({}) Tests run: {}, Failures: {}\n", failures == 0 ? "PASSED" : "FAILED",
                             tests_run, failures);
    return failures == 0 ? 0 : 1;
}
