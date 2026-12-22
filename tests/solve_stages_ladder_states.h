#pragma once

#include "solve_stages_checks.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <vector>

// The hand-written states of the ladder rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// The square's four exterior nodes, then `hand_nodes` as nodes 4 on, then `bisectors` as edges 4 on.
struct ladder_setup
{
    std::vector<skeleton_solver::vector2> hand_nodes;
    std::vector<hand_bisector> bisectors;
};

[[nodiscard]] skeleton_solver::detail::solver_state make_ladder_state(ladder_setup const& setup);
// A bisector between walls 0 and 2 of the square, which are parallel.
[[nodiscard]] hand_bisector make_parallel_parented(skeleton_solver::node_id source, skeleton_solver::vector2 basis);
[[nodiscard]] hand_bisector make_parented_bisector(skeleton_solver::node_id source, skeleton_solver::vector2 basis,
                                                   skeleton_solver::clockwise_parent_id clockwise,
                                                   skeleton_solver::widdershins_parent_id widdershins);
// The state holds `count` diagnostics, each of a coaxial completion.
void expect_coaxial_completions(skeleton_solver::detail::solver_state const& state, std::size_t count);
}
