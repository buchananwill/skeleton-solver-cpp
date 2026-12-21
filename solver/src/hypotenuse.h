#pragma once

namespace skeleton_solver::detail
{
// Above every difference of two in-polygon unit-space points (at most 2.0001), which no far position is bound by.
inline constexpr double fast_operand_ceiling = 4.0;
// A plain root loses precision below about 1.49e-154.
inline constexpr double fast_operand_floor = 1e-150;

// The plain root of squares, for operands both finite, the larger magnitude at most `fast_operand_ceiling` and zero or
// at least `fast_operand_floor`. Within those bounds it can differ from the slow form by an ulp, so a site takes it
// only where a differential shows no bit change.
[[nodiscard]] double compute_hypotenuse(double first, double second);
// Math.hypot(a, b), the form every other site takes.
[[nodiscard]] double compute_hypotenuse_slow(double first, double second);
}
