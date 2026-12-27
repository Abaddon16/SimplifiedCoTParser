#pragma once

#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include <utility>
#include <variant>

namespace result_detail {
    inline constexpr const auto* ERROR_ON_VALUE = "Result::error() called on a Result that holds a value";
    inline constexpr const auto* VALUE_ON_ERROR = "Result: dereferenced a Result that holds an error";

    // Misusing an accessor is a caller bug, not bad input: say what happened, then stop.
    [[noreturn]] inline void fail(const char* const message) noexcept {
        std::fputs(message, stderr);
        std::fputc('\n', stderr);
        std::abort();
    }

    // Returns p unchanged, or never returns. The compiler sees the null case end in fail().
    template <class U>
    [[nodiscard]] const U* checked(const U* const p, const char* const message) noexcept {
        if (p == nullptr) fail(message);
        return p;
    }
} // namespace result_detail

// Holds either a success value (T) or an error (E): never both, never neither.
// Header-only because it is a template. The interface mirrors std::expected.
template <class T, class E>
class [[nodiscard]] Result {
    static_assert(!std::is_same_v<T, E>, "Result<T, E>: T and E must be different types");

  public:
    // Deliberately NOT explicit, so `return value;` and `return error;` convert implicitly.
    Result(T value) : storage_{std::in_place_type<T>, std::move(value)} {}

    Result(E error) : storage_{std::in_place_type<E>, std::move(error)} {}

    [[nodiscard]] bool has_value() const noexcept { return std::holds_alternative<T>(storage_); }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }

    // Precondition for operator* and operator->: has_value().
    // Violating it prints a message and aborts, in every build type.
    [[nodiscard]] const T& operator*() const noexcept {
        return *result_detail::checked(std::get_if<T>(&storage_), result_detail::VALUE_ON_ERROR);
    }

    [[nodiscard]] const T* operator->() const noexcept {
        return result_detail::checked(std::get_if<T>(&storage_), result_detail::VALUE_ON_ERROR);
    }

    // Precondition: !has_value(). Violating it prints a message and aborts, in every build type.
    [[nodiscard]] const E& error() const noexcept {
        return *result_detail::checked(std::get_if<E>(&storage_), result_detail::ERROR_ON_VALUE);
    }

  private:
    std::variant<T, E> storage_;
};
