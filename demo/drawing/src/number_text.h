#pragma once

#include <array>
#include <charconv>
#include <concepts>
#include <string>

namespace skeleton_solver_demo::detail
{
// The characters `std::to_chars` writes for the value in the format given, which no locale touches.
template <typename Value, typename... Format>
[[nodiscard]] std::string make_digit_text(Value value, Format... format)
{
    std::array<char, 32> digits{};
    std::to_chars_result const written = std::to_chars(digits.data(), digits.data() + digits.size(), value, format...);
    return std::string{digits.data(), written.ptr};
}

template <std::integral Value>
[[nodiscard]] std::string make_integer_text(Value value)
{
    return make_digit_text(value);
}

// Scientific shortest form, or `nan`, `inf` or `-inf`.
[[nodiscard]] std::string make_magnitude_text(double value);
}
