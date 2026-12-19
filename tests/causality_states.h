#pragma once

#include "solver_state.h"
#include "stage_states.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <variant>
#include <vector>

// The hand-written graphs and the comparison of the stage rows of skeleton.solve_stages.causality.
namespace skeleton_solver_tests::detail
{
// The rows of the wall's line and the wall that dates a node, which the oracles read.
void add_wall_time_rows();

struct arc_parents
{
    skeleton_solver::clockwise_parent_id clockwise;
    skeleton_solver::widdershins_parent_id widdershins;
};

[[nodiscard]] arc_parents parents(int clockwise_wall, int widdershins_wall);

// Appends an interior edge with no target yet, between the two walls, from `source` and along `basis`.
skeleton_solver::edge_id add_hand_arc(skeleton_solver::detail::solver_state& state, skeleton_solver::node_id source,
                                      arc_parents between, skeleton_solver::vector2 basis);
// Gives an added edge its target, and so the target's in-edges and the source's out-edges.
void connect_hand_edge(skeleton_solver::graph& solved, skeleton_solver::edge_id id, skeleton_solver::node_id target);

struct expected_violation
{
    skeleton_solver::causality_oracle oracle;
    std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> element;
    double magnitude; // a NaN stands for any NaN
};

// A tolerance of 0 compares each magnitude bit for bit; any other is for a decimal with no binary form.
void expect_violations(std::vector<skeleton_solver::diagnostic> const& actual,
                       std::vector<expected_violation> const& expected, double tolerance);
}
