#include <array>
#include <cstddef>
#include <format>
#include <iostream>
#include <string>
#include <string_view>

#include "core/ParseError.h"
#include "core/TelemetryPacket.h"
#include "core/TelemetryParser.h"

namespace {
    struct TestPacket {
        const std::string_view uid;
        const std::string_view cot_type;
        const double lat, lon, hae;
        const int stale_sec;
    };
    struct AcceptCase {
        const std::string_view input;
        const TestPacket expected;
    };
    struct ErrorCase {
        const std::string_view input;
        const ParseError expected;
    };

    constexpr std::array invalid_cases{
        // README cases
        ErrorCase{"BRAVO-2|a-h-A-M-F|95.0000|-112.0000|1200.0|60", ParseError::InvalidPosition},
        ErrorCase{"CHARLIE-3|a-n-S-X|33.50|-112.30abc|10.0|120", ParseError::BadNumber},
        ErrorCase{"DELTA-4|a-f-G|33.50|-112.30|10.0", ParseError::WrongFieldCount},
        ErrorCase{"ECHO-5|a-f-G|33.50|-112.30|10.0|120|EXTRA", ParseError::WrongFieldCount},
        ErrorCase{"|a-f-G|33.50|-112.30|10.0|120", ParseError::EmptyField},

        // stale_sec range
        ErrorCase{"A|B|1|2|3|0", ParseError::StaleOutOfRange},
        ErrorCase{"A|B|1|2|3|86401", ParseError::StaleOutOfRange},
        ErrorCase{"A|B|1|2|3|-5", ParseError::StaleOutOfRange},

        // position just outside the valid range
        ErrorCase{"A|B|90.0001|0|0|1", ParseError::InvalidPosition},
        ErrorCase{"A|B|-90.0001|0|0|1", ParseError::InvalidPosition},
        ErrorCase{"A|B|0|180.0001|0|1", ParseError::InvalidPosition},
        ErrorCase{"A|B|0|-180.0001|0|1", ParseError::InvalidPosition},

        // nan / inf are valid doubles for from_chars, so the position check must reject them
        ErrorCase{"A|B|nan|2|3|60", ParseError::InvalidPosition},
        ErrorCase{"A|B|1|nan|3|60", ParseError::InvalidPosition},
        ErrorCase{"A|B|1|2|nan|60", ParseError::InvalidPosition},
        ErrorCase{"A|B|1|2|inf|60", ParseError::InvalidPosition},
        ErrorCase{"A|B|1|2|-inf|60", ParseError::InvalidPosition},
        ErrorCase{"A|B|inf|2|3|60", ParseError::InvalidPosition},

        // number formats the parser does not accept
        ErrorCase{"A|B|1|2|3|1.5", ParseError::BadNumber},
        ErrorCase{"A|B|1|2|3|+5", ParseError::BadNumber},
        ErrorCase{"A|B|1|2|3| 5", ParseError::BadNumber},
        ErrorCase{"A|B|1|2|3|5 ", ParseError::BadNumber},
        ErrorCase{"A|B|1|2|3|60\n", ParseError::BadNumber},
        ErrorCase{"A|B|1|2|3|60\r", ParseError::BadNumber},
        ErrorCase{"A|B|1|2|3|99999999999", ParseError::BadNumber},
        ErrorCase{"A|B|+5.0|2|3|60", ParseError::BadNumber},
        ErrorCase{"A|B|0x10|2|3|60", ParseError::BadNumber},
        ErrorCase{"A|B|1e999|2|3|60", ParseError::BadNumber},
        ErrorCase{"A|B|1|2|3|6a", ParseError::BadNumber},

        // precedence: field count, then empty field, then bad number, then position, then packet rules
        ErrorCase{"A|B|abc|1|1|", ParseError::EmptyField},
        ErrorCase{"A|B|100|200|x|0", ParseError::BadNumber},
        ErrorCase{"A|B|95|1|1|abc", ParseError::BadNumber},
        ErrorCase{"A|B|abc|2|3|0", ParseError::BadNumber},
        ErrorCase{"A|B|95|2|3|0", ParseError::InvalidPosition},
        ErrorCase{"A|B|1|2|3|0|", ParseError::WrongFieldCount},

        // empty fields, one at a time
        ErrorCase{"A||1|2|3|60", ParseError::EmptyField},
        ErrorCase{"A|B||2|3|60", ParseError::EmptyField},
        ErrorCase{"A|B|1||3|60", ParseError::EmptyField},
        ErrorCase{"A|B|1|2||60", ParseError::EmptyField},
        ErrorCase{"A|B|1|2|3|", ParseError::EmptyField},
        ErrorCase{"|||||", ParseError::EmptyField},

        // field count
        ErrorCase{"", ParseError::WrongFieldCount},
        ErrorCase{"no delimiters at all", ParseError::WrongFieldCount},
        ErrorCase{"A|B|1|2|3", ParseError::WrongFieldCount},
        ErrorCase{"A|B|1|2|3|60|", ParseError::WrongFieldCount},
        ErrorCase{"A|B|1|2|3|60||", ParseError::WrongFieldCount},
        ErrorCase{"||||||", ParseError::WrongFieldCount},
    };

    constexpr std::array accept_cases{
        // README case
        AcceptCase{"ALPHA-1|a-f-G-U-C|33.5427|-112.3578|341.5|300", TestPacket{"ALPHA-1", "a-f-G-U-C", 33.5427, -112.3578, 341.5, 300}},

        // distinct value in every position, so a swapped field is caught
        AcceptCase{"SWAP|a-h-G|12.5|-34.25|100.75|7", TestPacket{"SWAP", "a-h-G", 12.5, -34.25, 100.75, 7}},

        // exact edges of every range
        AcceptCase{"MAX|t|90|180|0|86400", TestPacket{"MAX", "t", 90.0, 180.0, 0.0, 86400}},
        AcceptCase{"MIN|t|-90|-180|0|1", TestPacket{"MIN", "t", -90.0, -180.0, 0.0, 1}},

        // negative and very large finite altitude
        AcceptCase{"LOW|a-n|0|0|-422.5|10", TestPacket{"LOW", "a-n", 0.0, 0.0, -422.5, 10}},
        AcceptCase{"BIG|t|0|0|1e308|1", TestPacket{"BIG", "t", 0.0, 0.0, 1e308, 1}},

        // number formats from_chars accepts
        AcceptCase{"EXP|t|1e1|2.5E0|1e2|7", TestPacket{"EXP", "t", 10.0, 2.5, 100.0, 7}},
        AcceptCase{"DOT|t|.5|5.|3|60", TestPacket{"DOT", "t", 0.5, 5.0, 3.0, 60}},

        // text fields are taken as-is: no trimming, any characters but the delimiter
        AcceptCase{"TRACK 01|a f|1|2|3|4", TestPacket{"TRACK 01", "a f", 1.0, 2.0, 3.0, 4}},
        AcceptCase{"7|t|1|2|3|4", TestPacket{"7", "t", 1.0, 2.0, 3.0, 4}},
    };

    int run_error_tests() {
        int failures = 0;
        for (const auto& [input, expected] : invalid_cases) {
            if (const auto result = parse_packet(input); result.has_value()) { // any value is an error
                ++failures;
                std::cout << std::format("FAIL (errorCase): {}\n\tExpected {}, got a packet\n", input, to_string(expected));
            } else if (result.error() != expected) { // we got the wrong error
                ++failures;
                std::cout << std::format("FAIL (errorCase): {}\n\tExpected {}, got {}\n", input, to_string(expected), to_string(result.error()));
            }
        }
        return failures;
    }
    int run_valid_tests() {
        int failures = 0;
        for (const auto& [input, expected] : accept_cases) {
            const auto result = parse_packet(input);

            if (!result.has_value()) { // it absolutely should have made a packet
                ++failures;
                std::cout << std::format("FAIL (validCase): {}\n\tExpected a packet, got {}\n", input, to_string(result.error()));
                continue;
            }
            const TelemetryPacket& p = *result;
            std::string diff; // empty == no differences
            if (p.uid() != expected.uid) diff += std::format("\tuid: expected {}, got {}\n", expected.uid, p.uid());
            if (p.uid().data() != input.data()) diff += "\tuid: Not a view of the input - data was copied\n";
            if (p.cot_type() != expected.cot_type) diff += std::format("\tcot_type: expected {}, got {}\n", expected.cot_type, p.cot_type());
            if (p.cot_type().data() != input.data() + expected.uid.size() + 1) diff += "\tcot_type: Not a view of the input - data was copied\n";
            // double comps here are safe due to the text parsing having property of "same decimal text = same double"
            if (p.position().lat() != expected.lat) diff += std::format("\tlat: expected {}, got {}\n", expected.lat, p.position().lat());
            if (p.position().lon() != expected.lon) diff += std::format("\tlon: expected {}, got {}\n", expected.lon, p.position().lon());
            if (p.position().hae() != expected.hae) diff += std::format("\thae: expected {}, got {}\n", expected.hae, p.position().hae());
            if (p.stale_sec() != expected.stale_sec) diff += std::format("\tstale_sec: expected {}, got {}\n", expected.stale_sec, p.stale_sec());

            if (!diff.empty()) {
                ++failures;
                std::cout << std::format("FAIL (validCase): {}\n{}\n", input, diff);
            }
        }
        return failures;
    }
} // namespace

int main() {
    const int failures = run_error_tests() + run_valid_tests();
    constexpr std::size_t tests_run = invalid_cases.size() + accept_cases.size();
    std::cout << std::format("[Parser Tests] ({}) Tests run: {}, Failures: {}\n", failures == 0 ? "PASSED" : "FAILED", tests_run, failures);
    return failures == 0 ? 0 : 1;
}
