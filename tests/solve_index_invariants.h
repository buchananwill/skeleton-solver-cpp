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
// Every id lies in its table and each table is as long as its ids imply; the rules below read ids unchecked, so a
// graph with a breach here is not read further.
[[nodiscard]] std::vector<std::string> find_range_breaches(skeleton_solver::graph const& solved);
// Each edge stands in its source's out_edges and, with a target, in that node's in_edges, which ascend.
[[nodiscard]] std::vector<std::string> find_adjacency_breaches(skeleton_solver::graph const& solved);
// An edge ends at its source exactly where it is a culled interior edge.
[[nodiscard]] std::vector<std::string> find_culling_breaches(skeleton_solver::graph const& solved);
}
