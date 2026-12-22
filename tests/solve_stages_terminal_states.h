#pragma once

#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solver_state.h"
#include "step_failure.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The hand-written states and the one check of the pair and triangle rows of skeleton.solve_stages.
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
    std::vector<int> targets;           // of each edge from the first interior one, -1 for none
    std::vector<added_node> added;      // the nodes the step appends, in order
    std::vector<node_in_edges> changed; // the nodes that were there, whose in-edges differ
    std::vector<int> culled;            // the interior edges that end culled
    std::size_t diagnostics = 0;
    bool is_closed = true; // the step's edges are accepted and retired
    double tolerance = 0;  // the position's, where it comes from a quotient of a normalised separation
};

enum class terminal_kind { pair, triangle };

struct terminal_row
{
    std::string name;
    skeleton_solver::detail::solver_state state;
    terminal_kind kind;
    std::vector<int> ids;
    terminal_expectation expected;
};

// The ladder state with each bisector listed as an out-edge of its source, so that it dates the node, and linked to
// wall 0, so that its retirement shows.
[[nodiscard]] skeleton_solver::detail::solver_state make_terminal_state(terminal_setup const& setup);
// A bisector between walls 2 and 0, clockwise parent 2: the mirror of make_parallel_parented.
[[nodiscard]] hand_bisector make_right_bisector(skeleton_solver::node_id source, skeleton_solver::vector2 basis);
[[nodiscard]] hand_bisector make_parented_bisector(skeleton_solver::node_id source, skeleton_solver::vector2 basis,
                                                   skeleton_solver::clockwise_parent_id clockwise,
                                                   skeleton_solver::widdershins_parent_id widdershins);
void check_terminal_row(terminal_row const& row);
}
