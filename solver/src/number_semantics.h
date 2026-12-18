#pragma once

#include <span>

namespace skeleton_solver::detail
{
[[nodiscard]] bool is_nan(double value);                         // Number.isNaN
[[nodiscard]] bool is_finite(double value);                      // Number.isFinite
[[nodiscard]] bool is_truthy(double value);                      // a number as a condition
[[nodiscard]] double minimum(double first, double second);       // Math.min(a, b)
[[nodiscard]] double maximum(double first, double second);       // Math.max(a, b)
[[nodiscard]] double minimum_of(std::span<double const> values); // Math.min(...values)
[[nodiscard]] double maximum_of(std::span<double const> values); // Math.max(...values)
}
