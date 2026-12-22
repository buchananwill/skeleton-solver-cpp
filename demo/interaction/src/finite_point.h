#pragma once

#include <cmath>

namespace skeleton_solver_demo::detail
{
template <typename Point>
[[nodiscard]] bool is_finite_point(Point point)
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}
}
