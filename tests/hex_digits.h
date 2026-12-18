#pragma once

#include <cstdint>
#include <string>

namespace skeleton_solver_tests
{
// The 16 lower-case hexadecimal digits of a bit pattern.
[[nodiscard]] std::string make_hex_digits(std::uint64_t value);
}
