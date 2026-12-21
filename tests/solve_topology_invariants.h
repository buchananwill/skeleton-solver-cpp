#pragma once

#include <string>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

// Soundness rules on the shape of a result's arcs (single-loop proof decision 9, fourth and fifth bullets); each
// reads ids unchecked, so a graph is range-checked first.
namespace skeleton_solver_tests::detail
{
// The arcs, one per node pair and culled edges left out, form one connected graph that reaches every exterior node and
// whose cycle rank is the hole count; an interior edge without a target is no arc and a breach.
[[nodiscard]] std::vector<std::string> find_connectivity_breaches(skeleton_solver::graph const& solved);
// Each wall's own source and target nodes are joined by a walk, in either direction, over interior edges that name the
// wall as a parent (upstream's I4, strong form).
[[nodiscard]] std::vector<std::string> find_face_breaches(skeleton_solver::graph const& solved);
}
