#pragma once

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
}
