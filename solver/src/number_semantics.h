#pragma once

#include <bit>
#include <cstdint>
#include <span>

namespace skeleton_solver::detail
{
// The NaN that a helper makes, where the platform's own may carry other bits.
inline constexpr double quiet_nan = std::bit_cast<double>(std::uint64_t{0x7ff8000000000000});

[[nodiscard]] bool is_nan(double value);                         // Number.isNaN
[[nodiscard]] bool is_finite(double value);                      // Number.isFinite
[[nodiscard]] bool is_truthy(double value);                      // a number as a condition
[[nodiscard]] double minimum(double first, double second);       // Math.min(a, b)
[[nodiscard]] double maximum(double first, double second);       // Math.max(a, b)
[[nodiscard]] double minimum_of(std::span<double const> values); // Math.min(...values)
[[nodiscard]] double maximum_of(std::span<double const> values); // Math.max(...values)
}
