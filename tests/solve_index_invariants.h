#pragma once

#include <string>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

// Soundness rules on a result's ids and adjacency (single-loop proof decision 9, second and third bullets).
namespace skeleton_solver_tests::detail
{
// Every id lies in its table and each table is as long as its ids imply.
[[nodiscard]] std::vector<std::string> find_range_breaches(skeleton_solver::graph const& solved);
// Each edge stands in its source's out_edges and, with a target, in that node's in_edges, which ascend and may hold an
// id twice (single-loop decision 17).
[[nodiscard]] std::vector<std::string> find_adjacency_breaches(skeleton_solver::graph const& solved);
// An edge ends at its source exactly where it is a culled interior edge.
[[nodiscard]] std::vector<std::string> find_culling_breaches(skeleton_solver::graph const& solved);
}
