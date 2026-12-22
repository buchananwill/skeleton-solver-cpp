#pragma once

#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solver_state.h"
#include "step_failure.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The hand-written states of the terminal and layer rows of skeleton.solve_stages, and the check of the pair and
// triangle rows.
namespace skeleton_solver_tests::detail
{
// A wall of the square turned to another basis.
struct turned_wall
{
    int wall{};
    skeleton_solver::vector2 basis;
};

struct terminal_setup
{
    ladder_setup scene;
    std::vector<turned_wall> turned;
};

struct wall_pair
{
    skeleton_solver::clockwise_parent_id clockwise;
    skeleton_solver::widdershins_parent_id widdershins;
};

struct node_in_edges
{
    int node{};
    std::vector<int> in_edges;
};

struct added_node
{
    skeleton_solver::vector2 position;
    std::vector<int> in_edges;
};

// What a step does to the state. Every node, edge and slot a row leaves out is as the row's state had it.
struct terminal_expectation
{
    std::optional<skeleton_solver::detail::step_failure_kind> failure;
    std::vector<std::optional<skeleton_solver::node_id>> targets; // of each edge from the first interior one
    std::vector<added_node> added;                                // the nodes the step appends, in order
    std::vector<node_in_edges> changed;                           // the nodes that were there, whose in-edges differ
    std::vector<skeleton_solver::edge_id> culled;                 // the interior edges that end culled
    std::size_t diagnostics = 0;
    bool is_closed = true; // the step's edges are accepted and retired
};

struct terminal_row
{
    std::string name;
    skeleton_solver::detail::solver_state state;
    std::vector<int> ids; // two for the pair's handler, three for the triangle's
    terminal_expectation expected;
};

// The ladder state with each bisector listed as an out-edge of its source, so that it dates the node, and linked to
// wall 0, so that its retirement shows.
[[nodiscard]] skeleton_solver::detail::solver_state make_terminal_state(terminal_setup const& setup);
// Three rays leaving one centre, (1, 1), from beyond it: every pairing diverges and no closure or completion exists.
[[nodiscard]] terminal_setup make_diverging_setup(std::array<wall_pair, 3> parents, std::vector<turned_wall> turned);
// 4, 5 and 6 at nodes of their own, 4 and 5 opposed half a unit apart: no pairing meets and no closure holds, so the
// ladder completes 4 with 5.
[[nodiscard]] terminal_setup make_completion_setup();
// A bisector between walls 2 and 0, clockwise parent 2: the mirror of make_parallel_parented.
[[nodiscard]] hand_bisector make_right_bisector(skeleton_solver::node_id source, skeleton_solver::vector2 basis);
void check_terminal_row(terminal_row const& row);
}
