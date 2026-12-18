#pragma once

#include "pun_check.h"

namespace skeleton_solver_tests
{
template <>
inline constexpr bool is_exempt<double, double> = true; // a point's (x, y)
}
