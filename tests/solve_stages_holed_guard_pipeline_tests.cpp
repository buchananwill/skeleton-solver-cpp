#include "boundary_checks.h"
#include "holed_guard.h"
#include "solve_stages_checks.h"
#include "solve_stages_holed_guard_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic_kind;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::solver_state;

[[nodiscard]] solver_state make_no_loop_crossing_state();

void check_no_guard_under_two_loops(solver_state const& state);
void check_gated_kinds(solver_state const& state, perceptual_floor_length floor,
                       std::vector<diagnostic_kind> const& expected);
void check_guard_leaves_the_graph_unchanged();

void add_holed_guard_pipeline_rows()
{
    add_test("skeleton.solve_stages.holed_guard.no_guard_on_one_loop",
             [] { check_no_guard_under_two_loops(make_one_loop_crossing_state()); });
    add_test("skeleton.solve_stages.holed_guard.no_guard_on_no_loop",
             [] { check_no_guard_under_two_loops(make_no_loop_crossing_state()); });
    add_test("skeleton.solve_stages.holed_guard.guard_reads_more_than_one_loop", [] {
        check_gated_kinds(make_crossing_diagonals_state(), guard_floor, {diagnostic_kind::holed_planarity_violation});
    });
    add_test("skeleton.solve_stages.holed_guard.guard_reads_the_given_floor",
             [] { check_gated_kinds(make_crossing_diagonals_state(), perceptual_floor_length{crossing_across}, {}); });
    add_test("skeleton.solve_stages.holed_guard.guard_leaves_the_graph_unchanged",
             check_guard_leaves_the_graph_unchanged);
}

// The crossing graph with no loop recorded, which the guard reads as -1 holes.
solver_state make_no_loop_crossing_state()
{
    solver_state state = make_one_loop_crossing_state();
    state.graph.loops.clear();
    return state;
}

// The guard itself has findings on this graph, so only the count of loops keeps them out.
void check_no_guard_under_two_loops(solver_state const& state)
{
    EXPECT_EQ(find_guard_kinds(state, guard_floor),
              (std::vector<diagnostic_kind>{diagnostic_kind::holed_topology_violation,
                                            diagnostic_kind::holed_planarity_violation}));
    check_gated_kinds(state, guard_floor, {});
}

void check_gated_kinds(solver_state const& state, perceptual_floor_length floor,
                       std::vector<diagnostic_kind> const& expected)
{
    EXPECT_EQ(list_kinds(skeleton_solver::detail::find_violations_if_holed(state.graph, floor)), expected);
}

// The solve's last snapshot is taken before the guard reads its two loops, so a guard that wrote to the graph shows.
void check_guard_leaves_the_graph_unchanged()
{
    std::vector<vector2> const inner = make_square_hole();
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = inner, .weights = {}}}};
    skeleton_solver::stepped_solve_outcome const outcome =
        skeleton_solver::solve_skeleton_stepped(make_holed_square_outline(), make_holed_options(holes));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome));
    auto const& solved = std::get<skeleton_solver::stepped_solve_result>(outcome);
    ASSERT_FALSE(solved.snapshots.empty());
    // Read directly, since deleting the guard's call in the solve changes nothing here
    // (ISSUE-holed-guard-order-unshown).
    EXPECT_FALSE(skeleton_solver::detail::find_violations_if_holed(solved.snapshots.back(), guard_floor).empty());
    expect_same_graph(solved.snapshots.back(), solved.result.graph);
}
}
