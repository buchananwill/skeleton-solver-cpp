#pragma once

#include <cstddef>

namespace skeleton_solver
{
struct graph;

// One fewer than the graph's loops, and 0 for a graph with none.
[[nodiscard]] std::size_t skeleton_hole_count(graph const& solved);
}
