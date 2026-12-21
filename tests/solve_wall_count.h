#pragma once

#include <cstddef>

namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver_tests::detail
{
// The graph's exterior nodes, which are the first nodes and the first edges.
[[nodiscard]] std::size_t count_walls(skeleton_solver::graph const& solved);
}
