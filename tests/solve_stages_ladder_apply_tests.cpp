#include "edge_queries.h"
#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "terminal_ladder.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::closure_position;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

void check_closure_terminates_culls_accepts_and_retires();
void check_closing_on_a_source_culls_only_that_edge();
void check_terminated_edge_is_not_terminated_again();
void check_finished_self_loop_is_culled_without_termination_nan();
void check_non_finite_position_fails_before_any_change_nan();
void check_ids_spanning_a_growing_edge_list();

[[nodiscard]] solver_state make_closing_state();
[[nodiscard]] bool is_culled(solver_state const& state, edge_id id);

void add_ladder_apply_rows()
{
    add_test("skeleton.solve_stages.ladder.apply.terminates_culls_accepts_and_retires",
             check_closure_terminates_culls_accepts_and_retires);
    add_test("skeleton.solve_stages.ladder.apply.closing_on_a_source_culls_only_that_edge",
             check_closing_on_a_source_culls_only_that_edge);
    add_test("skeleton.solve_stages.ladder.apply.terminated_edge_is_not_terminated_again",
             check_terminated_edge_is_not_terminated_again);
    add_test("skeleton.solve_stages.ladder.apply.finished_self_loop_is_culled_without_termination_nan",
             check_finished_self_loop_is_culled_without_termination_nan);
    add_test("skeleton.solve_stages.ladder.apply.non_finite_position_fails_before_any_change_nan",
             check_non_finite_position_fails_before_any_change_nan);
    add_test("skeleton.solve_stages.ladder.apply.ids_spanning_a_growing_edge_list",
             check_ids_spanning_a_growing_edge_list);
}

// Edges 4 and 5 from nodes 0 and 1, linked to each other.
solver_state make_closing_state()
{
    solver_state state = make_ladder_state({.hand_nodes = {},
                                            .bisectors = {make_parallel_parented(node_id{0}, point(0.5, 0.5)),
                                                          make_parallel_parented(node_id{1}, point(0.5, 0.5))}});
    set_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{5});
    set_links(state, edge_id{5}, clockwise_number{4}, widdershins_number{4});
    return state;
}

bool is_culled(solver_state const& state, edge_id id)
{
    return skeleton_solver::detail::get_interior_edge(state.graph, id).culled;
}

// Closing at (1, 1), which no node holds, makes node 4 and ends both edges there.
void check_closure_terminates_culls_accepts_and_retires()
{
    solver_state state = make_closing_state();
    std::vector<edge_id> const ids = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, ids, closure_position{point(1, 1)});
    EXPECT_FALSE(failed.has_value());
    ASSERT_EQ(state.graph.nodes.size(), 5U);
    expect_same_vector(state.graph.nodes[4].position, point(1, 1), "closing node");
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{4, 5}));
    EXPECT_EQ(target_of(state.graph, 4), 4);
    EXPECT_EQ(target_of(state.graph, 5), 4);
    EXPECT_FALSE(is_culled(state, edge_id{4}));
    EXPECT_FALSE(is_culled(state, edge_id{5}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{3}));
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
}

// Edge 4 is born at node 0 and edge 5 at node 1, so closing at node 0 makes only edge 4 a self-loop.
void check_closing_on_a_source_culls_only_that_edge()
{
    solver_state state = make_closing_state();
    std::vector<edge_id> const ids = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, ids, closure_position{point(0, 0)});
    EXPECT_FALSE(failed.has_value());
    EXPECT_EQ(state.graph.nodes.size(), 4U);
    EXPECT_EQ(target_of(state.graph, 4), 0);
    EXPECT_EQ(target_of(state.graph, 5), 0);
    EXPECT_EQ(list_ids(state.graph.nodes[0].in_edges.value), (std::vector<int>{3, 4, 5}));
    EXPECT_TRUE(is_culled(state, edge_id{4}));
    EXPECT_FALSE(is_culled(state, edge_id{5}));
}

// Edge 4 already ends at node 1, and a second entry there would duplicate it.
void check_terminated_edge_is_not_terminated_again()
{
    solver_state state = make_closing_state();
    connect_hand_edge(state.graph, edge_id{4}, node_id{1});
    std::vector<edge_id> const ids = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, ids, closure_position{point(1, 1)});
    EXPECT_FALSE(failed.has_value());
    EXPECT_EQ(target_of(state.graph, 4), 1);
    EXPECT_EQ(list_ids(state.graph.nodes[1].in_edges.value), (std::vector<int>{0, 4}));
    EXPECT_EQ(target_of(state.graph, 5), 4);
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{5}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
}

// With nothing unresolved no node is placed, so a position that is not finite fails nothing; edge 4 is already a
// self-loop and is culled all the same.
void check_finished_self_loop_is_culled_without_termination_nan()
{
    solver_state state = make_closing_state();
    connect_hand_edge(state.graph, edge_id{4}, node_id{0});
    connect_hand_edge(state.graph, edge_id{5}, node_id{2});
    std::vector<edge_id> const ids = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, ids, closure_position{point(not_a_number, 0)});
    EXPECT_FALSE(failed.has_value());
    EXPECT_EQ(state.graph.nodes.size(), 4U);
    EXPECT_TRUE(is_culled(state, edge_id{4}));
    EXPECT_FALSE(is_culled(state, edge_id{5}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
}

// The failure comes with the state as it was: nothing terminated, culled, accepted or retired.
void check_non_finite_position_fails_before_any_change_nan()
{
    solver_state state = make_closing_state();
    solver_state const before = state;
    std::vector<edge_id> const ids = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, ids, closure_position{point(not_a_number, 0)});
    ASSERT_TRUE(failed.has_value());
    EXPECT_EQ(*failed, step_failure_kind::non_finite_node);
    expect_same_graph(state.graph, before.graph);
    EXPECT_FALSE(is_culled(state, edge_id{4}));
    EXPECT_FALSE(is_culled(state, edge_id{5}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{5});
    expect_links(state, edge_id{5}, clockwise_number{4}, widdershins_number{4});
}

// The ids are the closing node's own in-edges, which terminating them there grows.
void check_ids_spanning_a_growing_edge_list()
{
    solver_state state = make_closing_state();
    node_id const closing = add_hand_node(state.graph, point(1, 1));
    std::vector<edge_id>& held = state.graph.nodes[static_cast<std::size_t>(closing.value)].in_edges.value;
    held = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, held, closure_position{point(1, 1)});
    EXPECT_FALSE(failed.has_value());
    EXPECT_EQ(list_ids(state.graph.nodes[4].in_edges.value), (std::vector<int>{4, 4, 5, 5}));
    EXPECT_EQ(target_of(state.graph, 4), 4);
    EXPECT_EQ(target_of(state.graph, 5), 4);
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
    expect_links(state, edge_id{5}, clockwise_number{-1}, widdershins_number{-1});
}
}
