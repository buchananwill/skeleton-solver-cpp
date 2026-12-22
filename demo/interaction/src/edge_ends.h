#pragma once

#include <skeleton_solver/vector2.h>

#include <array>
#include <cmath>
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

// Where the edge crosses the line at y, given that exactly one end is at or above it. Halving the ends keeps their y
// difference finite, and the weighted mean keeps x between the ends, so ends too far apart to subtract still give a
// finite x that is right.
// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
template <typename Point>
[[nodiscard]] double get_crossing_x(std::array<Point, 2> edge, double y)
{
    double const first_half = edge[0].y / 2;
    double const share = (y / 2 - first_half) / (edge[1].y / 2 - first_half);
    return std::fma(share, edge[1].x, (1 - share) * edge[0].x);
}
}
