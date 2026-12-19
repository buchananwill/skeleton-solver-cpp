#pragma once

#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <vector>

// The hand-written states of the ladder rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// The perceptual floor of the square, which is also its coaxiality lane.
inline constexpr double lane_length = 1e-6;

struct ladder_bisector
{
    int source_node;
    skeleton_solver::vector2 basis;
    int clockwise_wall;
    int widdershins_wall;
};

// The square's four exterior nodes, then `hand_nodes` as nodes 4 on, then `bisectors` as edges 4 on.
struct ladder_setup
{
    std::vector<skeleton_solver::vector2> hand_nodes;
    std::vector<ladder_bisector> bisectors;
};

[[nodiscard]] skeleton_solver::detail::solver_state make_ladder_state(ladder_setup const& setup);
[[nodiscard]] std::vector<skeleton_solver::edge_id> make_edge_ids(std::vector<int> const& numbers);
}
