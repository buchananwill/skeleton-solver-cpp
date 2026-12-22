#pragma once

namespace skeleton_solver_demo::detail
{
template <typename Point>
[[nodiscard]] bool is_same_point(Point first, Point second)
{
    return first.x == second.x && first.y == second.y;
}
}
