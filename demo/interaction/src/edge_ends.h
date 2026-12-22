#pragma once

#include "canvas_arithmetic.h"

#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <vector>

namespace skeleton_solver_demo::detail
{
using caller_segment = std::array<skeleton_solver::vector2, 2>;

// The ends of a closed loop's edge `at`, which runs from vertex `at` to the next one round.
template <typename Point>
[[nodiscard]] std::array<Point, 2> get_edge_ends(std::vector<Point> const& loop, std::size_t at)
{
    return {loop[at], loop[(at + 1) % loop.size()]};
}

// The weighted mean keeps x between the ends, so ends too far apart to subtract still give a finite x that is right.
template <typename Point>
[[nodiscard]] double get_crossing_x(std::array<Point, 2> edge, double y)
{
    return get_weighted_mean({edge[0].x, edge[1].x}, get_share({edge[0].y, edge[1].y}, y));
}
}
