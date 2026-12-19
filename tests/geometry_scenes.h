#pragma once

#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>

// The hand-built graphs and results of the rows of skeleton.geometry.
namespace skeleton_solver_tests::detail
{
enum class completeness { complete, incomplete };

// The exterior graph of the square (0, 0), (0, 2), (2, 2), (2, 0): nodes and edges 0 to 3, one loop.
[[nodiscard]] skeleton_solver::graph make_square_graph();
// The square with edge 4, an interior edge from node 0 of clockwise parent 1 and widdershins parent 3, and no target.
[[nodiscard]] skeleton_solver::graph make_square_graph_with_bisector();
// An outline of four walls and a hole of four: exterior ids 0 to 7 in the loops {0, 4} and {4, 4}.
[[nodiscard]] skeleton_solver::graph make_holed_graph();
[[nodiscard]] skeleton_solver::solve_result make_result(skeleton_solver::graph solved, completeness state);
}
