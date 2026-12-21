#pragma once

#include <limits>

namespace skeleton_solver_tests::detail
{
inline constexpr double quiet_nan = std::numeric_limits<double>::quiet_NaN();
inline constexpr double infinity = std::numeric_limits<double>::infinity();
}
