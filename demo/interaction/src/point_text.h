#pragma once

#include <string>

namespace skeleton_solver
{
struct vector2;
}

namespace skeleton_solver_demo::detail
{
// `(x, y)` in the shortest round trip.
[[nodiscard]] std::string make_point_text(skeleton_solver::vector2 point);
}
