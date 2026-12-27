#include <array>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <iostream>
#include <new>
#include <string_view>

#include "core/TelemetryParser.h"

namespace {
    std::size_t g_allocs = 0;

    struct Case {
        const std::string_view input;
    };

    bool run_alloc_tests() {
        constexpr std::array inputs{
            Case{"ALPHA-1|a-f-G-U-C|33.5427|-112.3578|341.5|300"},
            Case{"BRAVO-2|a-h-A-M-F|95.0000|-112.0000|1200.0|60"},
            Case{"CHARLIE-3|a-n-S-X|33.50|-112.30abc|10.0|120"},
            Case{"DELTA-4|a-f-G|33.50|-112.30|10.0"},
            Case{"ECHO-5|a-f-G|33.50|-112.30|10.0|120|EXTRA"},
            Case{"|a-f-G|33.50|-112.30|10.0|120"},
            Case{"A|B|1|2|3|0"}};

        std::size_t before{};
        std::size_t after{};

        before = g_allocs;
        const auto i = new int{1};
        const auto* a = new char[8];
        after = g_allocs - before;
        std::cout << std::format("Sanity Probe, allocations: {} == 2? {}\n", after, (after == 2));
        delete i;
        delete[] a;
        if (after != 2) return false;

        std::size_t zero_allocation_parses = 0;
        for (const auto& [input] : inputs) {
            before = g_allocs;
            static_cast<void>(parse_packet(input));
            // dropping result on purpose, nature of this test is to solely test allocations, not the parsing.
            const auto alloc_diff = g_allocs - before;
            std::cout << std::format("\tAllocations in Parse_Packet: {}\n", alloc_diff);
            zero_allocation_parses += (alloc_diff == 0) ? 1 : 0;
        }
        std::cout << std::format("Correct Allocation Count {}/{}\n\n", zero_allocation_parses, inputs.size());
        return zero_allocation_parses == inputs.size();
    }
} // namespace

/* specifically for testing allocations, not related to the parser at all so the throw isn't relevant to the project constraints
 * important notes:
 * - aligned `new`/over-aligned types: nothing here allocates over-aligned so it's ignored. Will silently miss if that is added.
 * - direct malloc/calloc, etc: nothing here does that, so it's not accounted for
 * - not thread-safe: tests are single-threaded here, so no thread safety has been implemented. Could be added via std::atomic<std::size_t>
 */
void* operator new(const std::size_t n) {
    ++g_allocs;
    if (void* p = std::malloc(n)) return p;
    throw std::bad_alloc{};
}

void* operator new[](const std::size_t n) { return operator new(n); }

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmismatched-new-delete" // the new and delete are matched but they don't register as such. This is fine.
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, const std::size_t) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete[](void* p, const std::size_t) noexcept { std::free(p); }
#pragma GCC diagnostic pop

int main() { return run_alloc_tests() ? 0 : 1; }
