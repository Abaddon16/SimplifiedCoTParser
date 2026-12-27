#pragma once

#include <string_view>

enum class ParseError {
    InvalidPosition,
    BadNumber,
    WrongFieldCount,
    EmptyField,
    StaleOutOfRange
};

[[nodiscard]] constexpr std::string_view to_string(const ParseError e) noexcept {
    switch (e) {
        case ParseError::InvalidPosition:
            return "InvalidPosition";
        case ParseError::BadNumber:
            return "BadNumber";
        case ParseError::WrongFieldCount:
            return "WrongFieldCount";
        case ParseError::EmptyField:
            return "EmptyField";
        case ParseError::StaleOutOfRange:
            return "StaleOutOfRange";
    }
    return "unknown error";
}
