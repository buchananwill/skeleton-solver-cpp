#pragma once

namespace skeleton_solver::detail
{
// The root of squares, for a caller in unit space (SSC.D293). Precondition, not an input check: both operands are
// finite, and the larger magnitude is at most 4 and either zero or at least 1e-150 (any difference in unit space is at
// most 2.0001, and a plain root loses precision below about 1.49e-154). An assert canaries it where NDEBUG is off; its
// violation has no test, as an assert aborts (CT.R15 gap, no death test).
[[nodiscard]] double compute_hypotenuse(double first, double second);
// Math.hypot(a, b), for a caller in the caller's units, where V8's scaling can matter.
[[nodiscard]] double compute_hypotenuse_slow(double first, double second);
}
