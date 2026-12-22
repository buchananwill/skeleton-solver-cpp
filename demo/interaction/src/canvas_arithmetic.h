#pragma once

#include <skeleton_solver/strong_value.h>

#include <array>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo::detail
{
using line_share = skeleton_solver::strong_value<struct line_share_tag, double>; // 0 at a line's first end, 1 at its
                                                                                 // second
using canvas_direction = skeleton_solver::strong_value<struct canvas_direction_tag, canvas_point>;

// The share of the way between two ends, which differ, at which their coordinate is `at`.
[[nodiscard]] line_share get_share(std::array<double, 2> ends, double at);
[[nodiscard]] double get_weighted_mean(std::array<double, 2> ends, line_share share);
[[nodiscard]] double get_dot_product(canvas_point first, canvas_point second);
[[nodiscard]] canvas_point get_point_along(canvas_point from, canvas_direction direction, double distance);
}
