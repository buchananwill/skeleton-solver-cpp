#pragma once

#include <cstdint>

namespace skeleton_solver::detail
{
// Bits equal exactly where SameValueZero, the equality of a JavaScript Map's keys, holds: +0 and -0 are one key, and
// every NaN is one.
[[nodiscard]] std::uint64_t make_same_value_zero_key(double value);
}
