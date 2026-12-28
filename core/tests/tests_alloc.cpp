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
    constexpr std::array inputs{
        Case{"ALPHA-1|a-f-G-U-C|33.5427|-112.3578|341.5|300"},
        Case{"BRAVO-2|a-h-A-M-F|95.0000|-112.0000|1200.0|60"},
        Case{"CHARLIE-3|a-n-S-X|33.50|-112.30abc|10.0|120"},
        Case{"DELTA-4|a-f-G|33.50|-112.30|10.0"},
        Case{"ECHO-5|a-f-G|33.50|-112.30|10.0|120|EXTRA"},
        Case{"|a-f-G|33.50|-112.30|10.0|120"},
        Case{"A|B|1|2|3|0"}};

    int run_alloc_tests() {
        std::size_t before_start{};
        std::size_t after{};

        before_start = g_allocs;
        const auto i = new int{1};
        const auto* a = new char[8];
        after = g_allocs - before_start;
        if (after != 2) std::cout << std::format("FAIL (Sanity Check): allocations: {} != 2, something broke.\n", after);
        delete i;
        delete[] a;
        if (after != 2) return 1;

        int non_zero_alloc_parses = 0;
        for (const auto& [input] : inputs) {
            const auto before = g_allocs;
            static_cast<void>(parse_packet(input)); // dropping result on purpose, nature of this test is to solely test allocations, not the parsing.
            if (const auto alloc_diff = g_allocs - before; alloc_diff != 0) {
                ++non_zero_alloc_parses;
                std::cout << std::format("FAIL (allocCase): {}\n\tExpected 0 allocs, got {}\n", input, alloc_diff);
            }
        }
        if (non_zero_alloc_parses != 0) std::cout << std::format("Failed Allocation Count {}/{}\n\n", non_zero_alloc_parses, inputs.size());
        return non_zero_alloc_parses;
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

int main() {
    const int failures = run_alloc_tests();
    constexpr std::size_t tests_run = inputs.size();
    std::cout << std::format("[Alloc Tests] ({}) Tests run: {}, Failures: {}\n", failures == 0 ? "PASSED" : "FAILED", tests_run, failures);
    return failures == 0 ? 0 : 1;
}
