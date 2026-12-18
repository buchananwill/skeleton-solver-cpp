#pragma once

#include <array>
#include <charconv>
#include <concepts>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
// Decimal digits that no locale touches.
template <std::integral Value>
[[nodiscard]] std::string make_integer_text(Value value)
{
    std::array<char, 24> digits{};
    std::to_chars_result const written = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    return std::string{digits.data(), written.ptr};
}

// ` name="value"`, as an SVG element takes it.
void append_attribute(std::string& markup, std::string_view name, int value);

// Scientific shortest form, or `nan`, `inf` or `-inf`.
[[nodiscard]] std::string make_magnitude_text(double value);
}
