#pragma once

#include "canvas_arithmetic.h"

#include <array>

namespace skeleton_solver_demo::detail
{
// Whether exactly one end of the edge is at or above the line at y, the even-odd rule's test of a crossing.
template <typename Point>
[[nodiscard]] bool is_spanning(std::array<Point, 2> edge, double y)
{
    return (edge[0].y <= y) != (edge[1].y <= y);
}

// The weighted mean keeps x between the ends, so ends too far apart to subtract still give a finite x that is right.
template <typename Point>
[[nodiscard]] double get_crossing_x(std::array<Point, 2> edge, double y)
{
    return get_weighted_mean({edge[0].x, edge[1].x}, get_share({edge[0].y, edge[1].y}, y));
}
}
