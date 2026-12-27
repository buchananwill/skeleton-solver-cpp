#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
// The 16 lower-case hexadecimal digits of the number's eight bytes, least significant byte first, which is their
// order in a little-endian memory whatever the host's order (Godot package decisions 56 and 57).
[[nodiscard]] std::string make_byte_digits(double value);
// The number whose bytes those 16 lower-case digits are, or nothing for any other text.
[[nodiscard]] std::optional<double> read_byte_digits(std::string_view digits);
}
