#include "collision_event.h"
#include "edge_queries.h"
#include "graph_edits.h"
#include "same_bits.h"
#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "terminal_ladder.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::closure_position;
using skeleton_solver::detail::colliding_edges;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::terminal_rung;

constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();

enum class rung_kind { none, closure, completion };

struct expected_rung
{
    rung_kind kind;
    vector2 position;
    int first;
    int second;
};

struct parents_row
{
    std::string name;
    ladder_setup setup;
    std::vector<int> ids;
    std::vector<int> expected;
};

struct degenerate_row
{
    std::string name;
    ladder_setup setup;
    std::vector<int> ids;
    std::optional<vector2> expected;
};

struct climb_row
{
    std::string name;
    ladder_setup setup;
    std::vector<int> ids;
    expected_rung expected;
};

void check_lane_is_the_floor();
void check_parents(parents_row const& row);
void check_degenerate(degenerate_row const& row);
void check_climb(climb_row const& row);
void check_closure_terminates_culls_accepts_and_retires();
void check_closing_on_a_source_culls_only_that_edge();
void check_terminated_edge_is_not_terminated_again();
void check_finished_self_loop_is_culled_without_termination_nan();
void check_non_finite_position_fails_before_any_change_nan();

[[nodiscard]] ladder_bisector make_parallel_parented(int source_node, vector2 basis);
[[nodiscard]] ladder_bisector make_crossed_parented(int source_node, vector2 basis);
[[nodiscard]] expected_rung make_no_rung();
[[nodiscard]] expected_rung make_closure(double x, double y);
[[nodiscard]] expected_rung make_completion(int first, int second);
[[nodiscard]] solver_state make_closing_state();
[[nodiscard]] int count_in_edge(solver_state const& state, int node, int edge);
[[nodiscard]] bool is_culled(solver_state const& state, int edge);

void add_ladder_rows()
{
    vector2 const up = point(0, 1);
    vector2 const down = point(0, -1);
    vector2 const right = point(1, 0);
    vector2 const left = point(-1, 0);
    vector2 const diagonal = point(0.5, 0.5);
    add_test("skeleton.solve_stages.ladder.lane_is_the_floor", check_lane_is_the_floor);

    std::vector<ladder_bisector> const three_parented_edges{
        {.source_node = 0, .basis = diagonal, .clockwise_wall = 0, .widdershins_wall = 3},
        {.source_node = 0, .basis = diagonal, .clockwise_wall = 1, .widdershins_wall = 0},
        {.source_node = 0, .basis = diagonal, .clockwise_wall = 3, .widdershins_wall = 2}};
    std::vector<parents_row> const parents_rows{{.name = "first_seen_clockwise_before_widdershins",
                                                 .setup = {.hand_nodes = {}, .bisectors = three_parented_edges},
                                                 .ids = {4, 5, 6},
                                                 .expected = {0, 3, 1, 2}},
                                                {.name = "first_seen_follows_the_given_ids",
                                                 .setup = {.hand_nodes = {}, .bisectors = three_parented_edges},
                                                 .ids = {6, 5, 4},
                                                 .expected = {3, 2, 1, 0}}};
    for (parents_row const& row : parents_rows)
    {
        add_test("skeleton.solve_stages.ladder.parents." + row.name, [row] { check_parents(row); });
    }

    double const lane = lane_length;
    double const before_window = 0.9e-8;
    double const middle = 0.4e-8;
    double const past_window = 1.2e-8;
    double const chained_middle = 0.6e-8;
    std::vector<degenerate_row> const degenerate_rows{
        {.name = "first_anchor_in_id_order_forward_arrival_at_birth",
         .setup = {.hand_nodes = {}, .bisectors = {make_parallel_parented(0, up), make_parallel_parented(1, down)}},
         .ids = {4, 5},
         .expected = point(0, 0)},
        {.name = "first_anchor_in_id_order_reversed",
         .setup = {.hand_nodes = {}, .bisectors = {make_parallel_parented(0, up), make_parallel_parented(1, down)}},
         .ids = {5, 4},
         .expected = point(0, 2)},
        {.name = "unreachable_first_anchor_falls_through",
         .setup = {.hand_nodes = {}, .bisectors = {make_parallel_parented(0, up), make_parallel_parented(1, right)}},
         .ids = {4, 5},
         .expected = point(0, 2)},
        {.name = "anchors_behind_every_ray_find_none",
         .setup = {.hand_nodes = {}, .bisectors = {make_parallel_parented(0, down), make_parallel_parented(1, up)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "lateral_below_the_lane_is_accepted",
         .setup = {.hand_nodes = {point(1, lane / 2)},
                   .bisectors = {make_parallel_parented(0, right), make_parallel_parented(4, right)}},
         .ids = {4, 5},
         .expected = point(1, lane / 2)},
        {.name = "lateral_at_the_lane_is_refused",
         .setup = {.hand_nodes = {point(1, lane)},
                   .bisectors = {make_parallel_parented(0, right), make_parallel_parented(4, right)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "arrival_before_birth_is_refused",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(0, up), make_parallel_parented(4, left)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "edge_sourced_at_the_anchor_arrives_at_its_birth",
         .setup = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(0, diagonal), make_parallel_parented(0, point(-0.5, 0.5))}},
         .ids = {4, 5},
         .expected = point(0, 0)},
        {.name = "arrivals_apart_are_refused",
         .setup = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(0, right),
                                 {.source_node = 3, .basis = left, .clockwise_wall = 2, .widdershins_wall = 1}}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "arrivals_within_the_window_of_the_first_are_accepted",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(0, point(1 - before_window, 0)),
                                 make_parallel_parented(0, point(1 - middle, 0)), make_parallel_parented(4, right)}},
         .ids = {4, 5, 6},
         .expected = point(1, 0)},
        {.name = "arrivals_chained_but_not_anchored_on_the_first_are_refused",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(0, point(1 - past_window, 0)),
                                 make_parallel_parented(0, point(1 - chained_middle, 0)),
                                 make_parallel_parented(4, right)}},
         .ids = {4, 5, 6},
         .expected = std::nullopt},
        {.name = "nan_basis_refuses_the_anchor_nan",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(0, point(not_a_number, 0)), make_parallel_parented(4, right)}},
         .ids = {4, 5},
         .expected = std::nullopt}};
    for (degenerate_row const& row : degenerate_rows)
    {
        add_test("skeleton.solve_stages.ladder.degenerate." + row.name, [row] { check_degenerate(row); });
    }

    std::vector<ladder_bisector> const corridor_pair{make_parallel_parented(0, up), make_parallel_parented(4, down)};
    std::vector<ladder_bisector> const four_crossed_parented{
        make_crossed_parented(0, up), make_crossed_parented(4, down), make_crossed_parented(5, down),
        make_crossed_parented(6, down)};
    std::vector<climb_row> const climb_rows{
        {.name = "degenerate_closure_comes_before_the_completion",
         .setup = {.hand_nodes = {}, .bisectors = {make_parallel_parented(0, up), make_parallel_parented(1, down)}},
         .ids = {4, 5},
         .expected = make_closure(0, 0)},
        {.name = "same_direction_closes_at_the_leading_source",
         .setup = {.hand_nodes = {point(1, 1)},
                   .bisectors = {make_parallel_parented(0, up), make_parallel_parented(4, up)}},
         .ids = {4, 5},
         .expected = make_closure(1, 1)},
        {.name = "same_direction_closes_at_the_leading_source_ids_reversed",
         .setup = {.hand_nodes = {point(1, 1)},
                   .bisectors = {make_parallel_parented(0, up), make_parallel_parented(4, up)}},
         .ids = {5, 4},
         .expected = make_closure(1, 1)},
        {.name = "approaching_corridor_off_the_lane_ties_to_the_lowest_id",
         .setup = {.hand_nodes = {point(1, 2)}, .bisectors = corridor_pair},
         .ids = {4, 5},
         .expected = make_closure(0, 0)},
        {.name = "approaching_corridor_off_the_lane_ties_to_the_lowest_id_ids_reversed",
         .setup = {.hand_nodes = {point(1, 2)}, .bisectors = corridor_pair},
         .ids = {5, 4},
         .expected = make_closure(0, 0)},
        {.name = "corridor_just_past_the_lane_closes",
         .setup = {.hand_nodes = {point(2 * lane, 2)}, .bisectors = corridor_pair},
         .ids = {4, 5},
         .expected = make_closure(0, 0)},
        {.name = "corridor_inside_the_lane_is_priced_so_the_completion_follows",
         .setup = {.hand_nodes = {point(lane / 2, 2)}, .bisectors = corridor_pair},
         .ids = {4, 5},
         .expected = make_completion(4, 5)},
        {.name = "non_parallel_parents_refuse_the_closure",
         .setup = {.hand_nodes = {point(1, 1)},
                   .bisectors = {make_parallel_parented(0, up),
                                 {.source_node = 4, .basis = up, .clockwise_wall = 0, .widdershins_wall = 1}}},
         .ids = {4, 5},
         .expected = make_no_rung()},
        {.name = "non_parallel_bases_refuse_the_closure",
         .setup = {.hand_nodes = {point(1, 1)},
                   .bisectors = {make_parallel_parented(0, up), make_parallel_parented(4, right)}},
         .ids = {4, 5},
         .expected = make_no_rung()},
        {.name = "retreating_pair_has_no_leading_source",
         .setup = {.hand_nodes = {point(1, 2)},
                   .bisectors = {make_parallel_parented(0, down), make_parallel_parented(4, up)}},
         .ids = {4, 5},
         .expected = make_no_rung()},
        {.name = "level_sources_have_no_leading_source",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(0, up), make_parallel_parented(4, up)}},
         .ids = {4, 5},
         .expected = make_no_rung()},
        {.name = "completion_takes_the_least_offset_first_of_ties",
         .setup = {.hand_nodes = {point(1, 2), point(0.5, 2), point(0.5, 3)}, .bisectors = four_crossed_parented},
         .ids = {4, 5, 6, 7},
         .expected = make_completion(4, 6)},
        {.name = "completion_ties_follow_the_given_order",
         .setup = {.hand_nodes = {point(1, 2), point(0.5, 2), point(0.5, 3)}, .bisectors = four_crossed_parented},
         .ids = {7, 6, 5, 4},
         .expected = make_completion(7, 4)}};
    for (climb_row const& row : climb_rows)
    {
        add_test("skeleton.solve_stages.ladder.climb." + row.name, [row] { check_climb(row); });
    }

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
}

ladder_bisector make_parallel_parented(int source_node, vector2 basis)
{
    return ladder_bisector{.source_node = source_node, .basis = basis, .clockwise_wall = 0, .widdershins_wall = 2};
}

ladder_bisector make_crossed_parented(int source_node, vector2 basis)
{
    return ladder_bisector{.source_node = source_node, .basis = basis, .clockwise_wall = 0, .widdershins_wall = 1};
}

expected_rung make_no_rung()
{
    return expected_rung{.kind = rung_kind::none, .position = point(0, 0), .first = -1, .second = -1};
}

expected_rung make_closure(double x, double y)
{
    return expected_rung{.kind = rung_kind::closure, .position = point(x, y), .first = -1, .second = -1};
}

expected_rung make_completion(int first, int second)
{
    return expected_rung{.kind = rung_kind::completion, .position = point(0, 0), .first = first, .second = second};
}

// Edges 4 and 5 from nodes 0 and 1, linked to each other.
solver_state make_closing_state()
{
    solver_state state = make_ladder_state(
        {.hand_nodes = {},
         .bisectors = {make_parallel_parented(0, point(0.5, 0.5)), make_parallel_parented(1, point(0.5, 0.5))}});
    set_links(state, 4, 5, 5);
    set_links(state, 5, 4, 4);
    return state;
}

int count_in_edge(solver_state const& state, int node, int edge)
{
    std::vector<edge_id> const& held = state.graph.nodes[static_cast<std::size_t>(node)].in_edges.value;
    return static_cast<int>(std::ranges::count(held, edge_id{edge}));
}

bool is_culled(solver_state const& state, int edge)
{
    return skeleton_solver::detail::get_interior_edge(state.graph, edge_id{edge}).culled;
}

// The square's floor is 1e-6, and the lane rows write their distances against it.
void check_lane_is_the_floor()
{
    solver_state const state = make_ladder_state({.hand_nodes = {}, .bisectors = {}});
    EXPECT_TRUE(have_same_bits("lane", "lane_length", state.tolerances.lane.value, lane_length));
}

void check_parents(parents_row const& row)
{
    solver_state const state = make_ladder_state(row.setup);
    std::vector<edge_id> const ids = make_edge_ids(row.ids);
    std::vector<exterior_id> const parents = skeleton_solver::detail::find_distinct_parents(state.graph, ids);
    std::vector<int> listed;
    for (exterior_id const parent : parents)
    {
        listed.push_back(parent.value);
    }
    EXPECT_EQ(listed, row.expected);
}

void check_degenerate(degenerate_row const& row)
{
    solver_state const state = make_ladder_state(row.setup);
    std::vector<edge_id> const ids = make_edge_ids(row.ids);
    std::optional<closure_position> const found = skeleton_solver::detail::find_degenerate_closure(state, ids);
    ASSERT_EQ(found.has_value(), row.expected.has_value());
    if (found.has_value() && row.expected.has_value())
    {
        expect_same_vector(found->value, *row.expected, "closure");
    }
}

void check_climb(climb_row const& row)
{
    solver_state state = make_ladder_state(row.setup);
    std::vector<edge_id> const ids = make_edge_ids(row.ids);
    std::optional<terminal_rung> const rung = skeleton_solver::detail::climb_terminal_ladder(state, ids);
    if (row.expected.kind == rung_kind::none)
    {
        EXPECT_FALSE(rung.has_value());
        EXPECT_TRUE(state.diagnostics.empty());
        return;
    }
    ASSERT_TRUE(rung.has_value());
    if (row.expected.kind == rung_kind::closure)
    {
        ASSERT_TRUE(std::holds_alternative<closure_position>(*rung));
        expect_same_vector(std::get<closure_position>(*rung).value, row.expected.position, "closure");
        EXPECT_TRUE(state.diagnostics.empty());
        return;
    }
    ASSERT_TRUE(std::holds_alternative<colliding_edges>(*rung));
    colliding_edges const pair = std::get<colliding_edges>(*rung);
    EXPECT_EQ(pair.instigator.value.value, row.expected.first);
    EXPECT_EQ(pair.target.value.value, row.expected.second);
    ASSERT_EQ(state.diagnostics.size(), 1U);
    EXPECT_EQ(state.diagnostics.front().kind, skeleton_solver::diagnostic_kind::coaxial_completion);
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
    EXPECT_FALSE(is_culled(state, 4));
    EXPECT_FALSE(is_culled(state, 5));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{3}));
    EXPECT_EQ(number_link(state.wavefront[4].clockwise.value), -1);
    EXPECT_EQ(number_link(state.wavefront[4].widdershins.value), -1);
    EXPECT_EQ(number_link(state.wavefront[5].clockwise.value), -1);
    EXPECT_EQ(number_link(state.wavefront[5].widdershins.value), -1);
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
    EXPECT_EQ(count_in_edge(state, 0, 4), 1);
    EXPECT_EQ(count_in_edge(state, 0, 5), 1);
    EXPECT_TRUE(is_culled(state, 4));
    EXPECT_FALSE(is_culled(state, 5));
}

// Edge 4 already ends at node 1, and a second entry there would duplicate it.
void check_terminated_edge_is_not_terminated_again()
{
    solver_state state = make_closing_state();
    state.graph.edges[4].target = node_id{1};
    skeleton_solver::detail::add_in_edge(state.graph.nodes[1], edge_id{4});
    std::vector<edge_id> const ids = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, ids, closure_position{point(1, 1)});
    EXPECT_FALSE(failed.has_value());
    EXPECT_EQ(target_of(state.graph, 4), 1);
    EXPECT_EQ(count_in_edge(state, 1, 4), 1);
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
    state.graph.edges[4].target = node_id{0};
    state.graph.edges[5].target = node_id{2};
    std::vector<edge_id> const ids = make_edge_ids({4, 5});
    std::optional<step_failure_kind> const failed =
        skeleton_solver::detail::apply_closure(state, ids, closure_position{point(not_a_number, 0)});
    EXPECT_FALSE(failed.has_value());
    EXPECT_EQ(state.graph.nodes.size(), 4U);
    EXPECT_TRUE(is_culled(state, 4));
    EXPECT_FALSE(is_culled(state, 5));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_TRUE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    EXPECT_EQ(number_link(state.wavefront[4].clockwise.value), -1);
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
    EXPECT_FALSE(is_culled(state, 4));
    EXPECT_FALSE(is_culled(state, 5));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{4}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{5}));
    EXPECT_EQ(number_link(state.wavefront[4].clockwise.value), 5);
    EXPECT_EQ(number_link(state.wavefront[5].widdershins.value), 4);
}
}
