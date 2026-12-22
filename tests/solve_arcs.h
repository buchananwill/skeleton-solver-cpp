#pragma once

#include "segment.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <string>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests::detail
{
// How far two positions of a solve may part and still be one, in the caller's lengths.
using rounding_bar = skeleton_solver::strong_value<struct rounding_bar_tag, double>;

// One arc of the skeleton between two nodes.
struct solve_arc
{
    skeleton_solver::node_id source{};
    skeleton_solver::node_id target{};
    skeleton_solver::detail::segment line;
};

// 1e-9 of the input's largest absolute coordinate, or 1e-9 where that is less than 1: the rounding upstream's
// weighted-time-order test allows.
[[nodiscard]] rounding_bar make_rounding_bar(skeleton_solver_oracle::case_input const& input);
// The arcs, one per node pair, culled edges left out; an edge with no target or ending at its source is no arc.
[[nodiscard]] std::vector<solve_arc> list_solve_arcs(skeleton_solver::graph const& solved);
[[nodiscard]] std::string spell(solve_arc arc);
}
