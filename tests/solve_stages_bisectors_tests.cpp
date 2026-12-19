#include "bisection.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "same_bits.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "tolerance_constants.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::interior_edge;
using skeleton_solver::node_id;
using skeleton_solver::offset_time;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::sine_bar;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
// The expected bases are hand-written decimals, and 0.7071067811865476 is the rounded 1 / sqrt(2).
constexpr double decimal_tolerance = 1e-15;
constexpr double inward = 0.7071067811865476;

// Walls 0 and 3 of the square, the clockwise wall's basis (1, 0) and the widdershins wall's as given, at the
// resolution.
struct zero_rate_row
{
    std::string name;
    vector2 widdershins_basis;
    double resolution;
    vector2 expected;
};

struct bound_row
{
    std::string name;
    std::function<void(solver_state&)> edit;
    std::optional<double> expected_bound;
};

struct offset_row
{
    std::string name;
    std::optional<double> held;
    double offered;
    std::optional<double> expected;
};

// A first bisector as the first rings number it: its id, its parents and its neighbours.
struct first_bisector
{
    int id;
    int clockwise_parent;
    int widdershins_parent;
    int clockwise_neighbour;
    int widdershins_neighbour;
};

struct first_bisector_row
{
    std::string name;
    std::function<solver_state()> make_state;
    std::vector<first_bisector> expected;
};

void check_l_vertex_3_is_negated_into_the_l();
void check_square_vertex_0_keeps_its_sum();
void check_weights_are_each_parents_own();
void check_zero_rate(zero_rate_row const& row);
void check_birth_writes_edge_node_and_slots();
void check_accepted_parent_changes_nothing(int accepted_wall);
void check_sound_parents_bear_the_bisector();
void check_bound(bound_row const& row);
void check_offset(offset_row const& row);
void check_negative_zero_offset_is_stored_signed_zero();
void check_first_bisectors(first_bisector_row const& row);

[[nodiscard]] solver_state make_wide_rectangle_state();
[[nodiscard]] bisection make_corner_bisection();
[[nodiscard]] solver_state make_square_state_for_births();
[[nodiscard]] solver_state make_l_state_for_births();
[[nodiscard]] solver_state make_holed_state_for_births();
void expect_basis_near(vector2 actual, vector2 expected, std::string_view what);
void expect_optional_near(std::optional<offset_time> const& actual, std::optional<double> expected);

void edit_nothing(solver_state& state);
void edit_source_node_behind(solver_state& state);
void edit_target_node_behind(solver_state& state);
void edit_clockwise_parent_would_bound(solver_state& state);
void edit_widdershins_parent_would_bound(solver_state& state);
void edit_wall_basis_nan(solver_state& state);
void edit_wall_without_target(solver_state& state);
void edit_later_wall_bounds_later(solver_state& state);

void add_bisectors_rows()
{
    add_test("skeleton.solve_stages.bisectors.basis.l_vertex_3_is_negated_into_the_l",
             check_l_vertex_3_is_negated_into_the_l);
    add_test("skeleton.solve_stages.bisectors.basis.square_vertex_0_keeps_its_sum",
             check_square_vertex_0_keeps_its_sum);
    add_test("skeleton.solve_stages.bisectors.basis.weights_are_each_parents_own", check_weights_are_each_parents_own);
    std::vector<zero_rate_row> const zero_rate_rows{{.name = "anti_parallel_takes_the_clockwise_parents_basis",
                                                     .widdershins_basis = vector2{.x = -1, .y = 0},
                                                     .resolution = 1e-6,
                                                     .expected = vector2{.x = 1, .y = 0}},
                                                    {.name = "resolved_clockwise_turn_is_negated",
                                                     .widdershins_basis = vector2{.x = -1, .y = -1e-9},
                                                     .resolution = 1e-12,
                                                     .expected = vector2{.x = -1, .y = -5e-10}},
                                                    {.name = "turn_within_the_resolution_is_kept",
                                                     .widdershins_basis = vector2{.x = -1, .y = -1e-9},
                                                     .resolution = 1e-6,
                                                     .expected = vector2{.x = 1, .y = 5e-10}},
                                                    {.name = "widdershins_turn_is_kept",
                                                     .widdershins_basis = vector2{.x = -1, .y = 1e-9},
                                                     .resolution = 1e-12,
                                                     .expected = vector2{.x = 1, .y = -5e-10}}};
    for (zero_rate_row const& row : zero_rate_rows)
    {
        add_test("skeleton.solve_stages.bisectors.zero_rate." + row.name, [row] { check_zero_rate(row); });
    }
    add_test("skeleton.solve_stages.bisectors.birth.writes_edge_node_and_slots",
             check_birth_writes_edge_node_and_slots);
    add_test("skeleton.solve_stages.bisectors.bear.accepted_clockwise_parent_changes_nothing",
             [] { check_accepted_parent_changes_nothing(0); });
    add_test("skeleton.solve_stages.bisectors.bear.accepted_widdershins_parent_changes_nothing",
             [] { check_accepted_parent_changes_nothing(3); });
    add_test("skeleton.solve_stages.bisectors.bear.sound_parents_bear_the_bisector",
             check_sound_parents_bear_the_bisector);
    std::vector<bound_row> const bound_rows{
        {.name = "both_rays_ahead_bounds_at_two", .edit = edit_nothing, .expected_bound = 2.0},
        {.name = "source_ray_behind_leaves_unbounded", .edit = edit_source_node_behind, .expected_bound = std::nullopt},
        {.name = "target_ray_behind_leaves_unbounded", .edit = edit_target_node_behind, .expected_bound = std::nullopt},
        {.name = "clockwise_parent_is_skipped",
         .edit = edit_clockwise_parent_would_bound,
         .expected_bound = std::nullopt},
        {.name = "widdershins_parent_is_skipped",
         .edit = edit_widdershins_parent_would_bound,
         .expected_bound = std::nullopt},
        {.name = "wall_with_nan_basis_is_skipped_nan", .edit = edit_wall_basis_nan, .expected_bound = std::nullopt},
        {.name = "wall_without_target_is_skipped", .edit = edit_wall_without_target, .expected_bound = std::nullopt},
        {.name = "later_larger_time_keeps_the_minimum", .edit = edit_later_wall_bounds_later, .expected_bound = 2.0}};
    for (bound_row const& row : bound_rows)
    {
        add_test("skeleton.solve_stages.bisectors.bound." + row.name, [row] { check_bound(row); });
    }
    std::vector<offset_row> const offset_rows{
        {.name = "first_time_is_stored", .held = std::nullopt, .offered = 3, .expected = 3.0},
        {.name = "negative_time_leaves_none", .held = std::nullopt, .offered = -1, .expected = std::nullopt},
        {.name = "negative_time_leaves_the_held", .held = 5, .offered = -1, .expected = 5.0},
        {.name = "larger_time_keeps_the_held", .held = 3, .offered = 5, .expected = 3.0},
        {.name = "smaller_time_replaces_the_held", .held = 3, .offered = 2, .expected = 2.0},
        {.name = "zero_is_stored_first", .held = std::nullopt, .offered = 0, .expected = 0.0},
        {.name = "zero_replaces_the_held", .held = 3, .offered = 0, .expected = 0.0},
        {.name = "held_zero_stays_against_a_larger_time", .held = 0, .offered = 4, .expected = 0.0},
        {.name = "nan_is_stored_first_nan", .held = std::nullopt, .offered = not_a_number, .expected = not_a_number},
        {.name = "nan_replaces_the_held_nan", .held = 3, .offered = not_a_number, .expected = not_a_number},
        {.name = "held_nan_stays_nan", .held = not_a_number, .offered = 2, .expected = not_a_number}};
    for (offset_row const& row : offset_rows)
    {
        add_test("skeleton.solve_stages.bisectors.max_offset." + row.name, [row] { check_offset(row); });
    }
    add_test("skeleton.solve_stages.bisectors.max_offset.negative_zero_is_stored_signed_zero",
             check_negative_zero_offset_is_stored_signed_zero);
    std::vector<first_bisector_row> const first_rows{{.name = "square",
                                                      .make_state = make_square_state_for_births,
                                                      .expected = {{.id = 4,
                                                                    .clockwise_parent = 0,
                                                                    .widdershins_parent = 3,
                                                                    .clockwise_neighbour = 5,
                                                                    .widdershins_neighbour = 7},
                                                                   {.id = 5,
                                                                    .clockwise_parent = 1,
                                                                    .widdershins_parent = 0,
                                                                    .clockwise_neighbour = 6,
                                                                    .widdershins_neighbour = 4},
                                                                   {.id = 6,
                                                                    .clockwise_parent = 2,
                                                                    .widdershins_parent = 1,
                                                                    .clockwise_neighbour = 7,
                                                                    .widdershins_neighbour = 5},
                                                                   {.id = 7,
                                                                    .clockwise_parent = 3,
                                                                    .widdershins_parent = 2,
                                                                    .clockwise_neighbour = 4,
                                                                    .widdershins_neighbour = 6}}},
                                                     {.name = "l",
                                                      .make_state = make_l_state_for_births,
                                                      .expected = {{.id = 6,
                                                                    .clockwise_parent = 0,
                                                                    .widdershins_parent = 5,
                                                                    .clockwise_neighbour = 7,
                                                                    .widdershins_neighbour = 11},
                                                                   {.id = 7,
                                                                    .clockwise_parent = 1,
                                                                    .widdershins_parent = 0,
                                                                    .clockwise_neighbour = 8,
                                                                    .widdershins_neighbour = 6},
                                                                   {.id = 8,
                                                                    .clockwise_parent = 2,
                                                                    .widdershins_parent = 1,
                                                                    .clockwise_neighbour = 9,
                                                                    .widdershins_neighbour = 7},
                                                                   {.id = 9,
                                                                    .clockwise_parent = 3,
                                                                    .widdershins_parent = 2,
                                                                    .clockwise_neighbour = 10,
                                                                    .widdershins_neighbour = 8},
                                                                   {.id = 10,
                                                                    .clockwise_parent = 4,
                                                                    .widdershins_parent = 3,
                                                                    .clockwise_neighbour = 11,
                                                                    .widdershins_neighbour = 9},
                                                                   {.id = 11,
                                                                    .clockwise_parent = 5,
                                                                    .widdershins_parent = 4,
                                                                    .clockwise_neighbour = 6,
                                                                    .widdershins_neighbour = 10}}},
                                                     {.name = "two_loops",
                                                      .make_state = make_holed_state_for_births,
                                                      .expected = {{.id = 8,
                                                                    .clockwise_parent = 0,
                                                                    .widdershins_parent = 3,
                                                                    .clockwise_neighbour = 9,
                                                                    .widdershins_neighbour = 11},
                                                                   {.id = 9,
                                                                    .clockwise_parent = 1,
                                                                    .widdershins_parent = 0,
                                                                    .clockwise_neighbour = 10,
                                                                    .widdershins_neighbour = 8},
                                                                   {.id = 10,
                                                                    .clockwise_parent = 2,
                                                                    .widdershins_parent = 1,
                                                                    .clockwise_neighbour = 11,
                                                                    .widdershins_neighbour = 9},
                                                                   {.id = 11,
                                                                    .clockwise_parent = 3,
                                                                    .widdershins_parent = 2,
                                                                    .clockwise_neighbour = 8,
                                                                    .widdershins_neighbour = 10},
                                                                   {.id = 12,
                                                                    .clockwise_parent = 4,
                                                                    .widdershins_parent = 7,
                                                                    .clockwise_neighbour = 13,
                                                                    .widdershins_neighbour = 15},
                                                                   {.id = 13,
                                                                    .clockwise_parent = 5,
                                                                    .widdershins_parent = 4,
                                                                    .clockwise_neighbour = 14,
                                                                    .widdershins_neighbour = 12},
                                                                   {.id = 14,
                                                                    .clockwise_parent = 6,
                                                                    .widdershins_parent = 5,
                                                                    .clockwise_neighbour = 15,
                                                                    .widdershins_neighbour = 13},
                                                                   {.id = 15,
                                                                    .clockwise_parent = 7,
                                                                    .widdershins_parent = 6,
                                                                    .clockwise_neighbour = 12,
                                                                    .widdershins_neighbour = 14}}}};
    for (first_bisector_row const& row : first_rows)
    {
        add_test("skeleton.solve_stages.bisectors.first." + row.name, [row] { check_first_bisectors(row); });
    }
}

solver_state make_wide_rectangle_state()
{
    solver_state state = make_square_state_with_bisectors(0);
    state.graph.nodes[2].position = point(4, 2);
    state.graph.nodes[3].position = point(4, 0);
    return state;
}

bisection make_corner_bisection()
{
    return bisection{.clockwise_parent = clockwise_parent_id{edge_id{0}},
                     .widdershins_parent = widdershins_parent_id{edge_id{3}},
                     .source = node_id{0}};
}

solver_state make_square_state_for_births()
{
    return skeleton_solver::detail::make_solver_state(make_square_boundary());
}

solver_state make_l_state_for_births()
{
    return skeleton_solver::detail::make_solver_state(make_l_boundary());
}

solver_state make_holed_state_for_births()
{
    return skeleton_solver::detail::make_solver_state(make_holed_boundary());
}

void expect_basis_near(vector2 actual, vector2 expected, std::string_view what)
{
    EXPECT_NEAR(actual.x, expected.x, decimal_tolerance) << what << ".x";
    EXPECT_NEAR(actual.y, expected.y, decimal_tolerance) << what << ".y";
}

void expect_optional_near(std::optional<offset_time> const& actual, std::optional<double> expected)
{
    EXPECT_EQ(actual.has_value(), expected.has_value());
    if (!actual.has_value() || !expected.has_value())
    {
        return;
    }
    if (std::isnan(*expected))
    {
        EXPECT_TRUE(std::isnan(actual->value));
        return;
    }
    EXPECT_NEAR(actual->value, *expected, 1e-12) << "a bound computed from a root and a product";
}

// Events 10: at the L's vertex 3 the walls are 3 (clockwise, basis (1, 0)) and 2 (widdershins, basis (0, -1)), so the
// sum is (1, 1), the rate -0.707 and the basis (-0.707, -0.707), into the L, which makes the bisector reflex (12).
void check_l_vertex_3_is_negated_into_the_l()
{
    solver_state state = make_l_state_for_births();
    edge_id const id = skeleton_solver::detail::create_bisector(
        state, bisection{.clockwise_parent = clockwise_parent_id{edge_id{3}},
                         .widdershins_parent = widdershins_parent_id{edge_id{2}},
                         .source = node_id{3}});
    expect_basis_near(state.graph.edges[static_cast<std::size_t>(id.value)].basis, point(-inward, -inward), "basis");
    EXPECT_TRUE(skeleton_solver::detail::is_reflex(state.graph, id));
}

// Events 10: the square's vertex 0 has the sum (1, 1), the rate +0.707, so it keeps (0.707, 0.707) and is not reflex.
void check_square_vertex_0_keeps_its_sum()
{
    solver_state state = make_square_state_for_births();
    edge_id const id = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    expect_basis_near(state.graph.edges[static_cast<std::size_t>(id.value)].basis, point(inward, inward), "basis");
    EXPECT_FALSE(skeleton_solver::detail::is_reflex(state.graph, id));
}

// Wall 3 of the weighted quadrilateral has the weight 0.2 and a basis (-0.8, 0.6), and wall 2 has the weight 1 and the
// basis (0, -1): each basis takes the other parent's weight, so the sum is (-0.8, 0.6) + 0.2 * (0, 1) = (-0.8, 0.8).
// With the weights exchanged it would be (-0.16, 1.12).
void check_weights_are_each_parents_own()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_weighted_boundary());
    edge_id const id = skeleton_solver::detail::create_bisector(
        state, bisection{.clockwise_parent = clockwise_parent_id{edge_id{3}},
                         .widdershins_parent = widdershins_parent_id{edge_id{2}},
                         .source = node_id{3}});
    expect_basis_near(state.graph.edges[static_cast<std::size_t>(id.value)].basis, point(-inward, inward), "basis");
}

// Walls 0 and 3 of the square, with the clockwise wall's basis set to (1, 0) and the widdershins wall's to the row's.
void check_zero_rate(zero_rate_row const& row)
{
    solver_state state = make_square_state_for_births();
    state.graph.edges[0].basis = point(1, 0);
    state.graph.edges[3].basis = row.widdershins_basis;
    state.tolerances.resolution = sine_bar{row.resolution};
    edge_id const id = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    expect_basis_near(state.graph.edges[static_cast<std::size_t>(id.value)].basis, row.expected, "basis");
}

// Events 19 and node 7 14: the record, the edge, the node's out-edge, the slots and the sentinel length of a birth.
void check_birth_writes_edge_node_and_slots()
{
    solver_state state = make_square_state_for_births();
    edge_id const first = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    edge_id const second = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    EXPECT_EQ(first.value, 4);
    EXPECT_EQ(second.value, 5);
    EXPECT_EQ(state.graph.edges.size(), 6U);
    EXPECT_EQ(state.graph.interior_edges.size(), 2U);
    EXPECT_EQ(state.accepted.size(), 6U);
    EXPECT_EQ(state.wavefront.size(), 6U);
    EXPECT_FALSE(state.accepted[4]);
    EXPECT_FALSE(state.accepted[5]);
    EXPECT_EQ(number_link(state.wavefront[5].clockwise.value), -1);
    EXPECT_EQ(number_link(state.wavefront[5].widdershins.value), -1);
    EXPECT_EQ(state.graph.edges[5].source.value, 0);
    EXPECT_FALSE(state.graph.edges[5].target.has_value());
    EXPECT_EQ(list_ids(state.graph.nodes[0].out_edges.value), (std::vector<int>{0, 4, 5}));
    interior_edge const& born = state.graph.interior_edges[1];
    EXPECT_EQ(born.edge_id.value, 5);
    EXPECT_EQ(born.clockwise_parent.value.value, 0);
    EXPECT_EQ(born.widdershins_parent.value.value, 3);
    EXPECT_TRUE(
        have_same_bits("length", "largest finite", born.length.value, skeleton_solver::detail::largest_finite_double));
    EXPECT_FALSE(born.culled);
}

// Events 9: the failure changes nothing, whichever parent is accepted.
void check_accepted_parent_changes_nothing(int accepted_wall)
{
    solver_state state = make_square_state_for_births();
    state.accepted[static_cast<std::size_t>(accepted_wall)] = true;
    solver_state const before = state;
    skeleton_solver::detail::step_result<edge_id> const result =
        skeleton_solver::detail::bear_bisector(state, make_corner_bisection());
    ASSERT_TRUE(std::holds_alternative<step_failure_kind>(result));
    EXPECT_EQ(std::get<step_failure_kind>(result), step_failure_kind::accepted_parent);
    expect_same_graph(state.graph, before.graph);
    EXPECT_EQ(state.accepted, before.accepted);
    EXPECT_EQ(state.wavefront.size(), before.wavefront.size());
}

void check_sound_parents_bear_the_bisector()
{
    solver_state state = make_square_state_for_births();
    skeleton_solver::detail::step_result<edge_id> const result =
        skeleton_solver::detail::bear_bisector(state, make_corner_bisection());
    ASSERT_TRUE(std::holds_alternative<edge_id>(result));
    EXPECT_EQ(std::get<edge_id>(result).value, 4);
    EXPECT_EQ(state.graph.interior_edges.size(), 1U);
    EXPECT_EQ(state.accepted.size(), 5U);
}

// The 4 x 2 rectangle (0, 0), (0, 2), (4, 2), (4, 0): from its corner 0 the bisector runs along y = x and meets wall 1
// at (2, 2), after travelling 2 * sqrt(2) at the rate 0.707, so at the time 2. Each edit leaves a state in which a
// different test of the scan decides.
void check_bound(bound_row const& row)
{
    solver_state state = make_wide_rectangle_state();
    row.edit(state);
    edge_id const id = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    EXPECT_EQ(state.graph.interior_edges.back().edge_id.value, id.value);
    expect_optional_near(state.graph.interior_edges.back().max_offset, row.expected_bound);
}

void edit_nothing(solver_state&) {}

// Wall 1 would run from (3, 2), so the bisector is behind its source at (2, 2).
void edit_source_node_behind(solver_state& state)
{
    state.graph.nodes[1].position = point(3, 2);
}

// Wall 1 would end at (1, 2) and wall 2, running down from there, at (1, 1.5): the bisector is past both ends.
void edit_target_node_behind(solver_state& state)
{
    state.graph.nodes[2].position = point(1, 2);
    state.graph.nodes[3].position = point(1, 1.5);
}

// Wall 0, the clockwise parent, runs up x = 4 from node 3 to node 1 at (4, 6), where the bisector meets it ahead of
// both ends; the other walls are made to miss.
void edit_clockwise_parent_would_bound(solver_state& state)
{
    state.graph.nodes[1].position = point(4, 6);
    state.graph.edges[0].source = node_id{3};
    state.graph.edges[1].basis = point(-1, 0);
}

// Wall 3, the widdershins parent, runs left along y = 2 from node 2 to node 1, where the bisector meets it ahead of
// both ends; the other walls are made to miss.
void edit_widdershins_parent_would_bound(solver_state& state)
{
    state.graph.edges[3].source = node_id{2};
    state.graph.edges[3].target = node_id{1};
    state.graph.edges[1].basis = point(-1, 0);
}

void edit_wall_basis_nan(solver_state& state)
{
    state.graph.edges[1].basis = point(not_a_number, not_a_number);
}

void edit_wall_without_target(solver_state& state)
{
    state.graph.edges[1].target = std::nullopt;
}

// Wall 1 bounds at the time 2 and wall 2, made a wall up x = 6, at the time 6, which comes after it.
void edit_later_wall_bounds_later(solver_state& state)
{
    state.graph.nodes[2].position = point(6, 2);
    state.graph.nodes[3].position = point(6, 10);
    state.graph.edges[2].basis = point(0, 1);
}

void check_offset(offset_row const& row)
{
    interior_edge bisector{.edge_id = edge_id{4},
                           .clockwise_parent = clockwise_parent_id{edge_id{0}},
                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .length = skeleton_solver::length{skeleton_solver::detail::largest_finite_double},
                           .max_offset = std::nullopt,
                           .culled = false};
    if (row.held.has_value())
    {
        bisector.max_offset = offset_time{*row.held};
    }
    skeleton_solver::detail::update_max_offset(bisector, offset_time{row.offered});
    expect_optional_near(bisector.max_offset, row.expected);
}

// The test is `< 0`, which -0 passes, and the minimum of -0 with itself is -0.
void check_negative_zero_offset_is_stored_signed_zero()
{
    interior_edge bisector{.edge_id = edge_id{4},
                           .clockwise_parent = clockwise_parent_id{edge_id{0}},
                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .length = skeleton_solver::length{skeleton_solver::detail::largest_finite_double},
                           .max_offset = std::nullopt,
                           .culled = false};
    skeleton_solver::detail::update_max_offset(bisector, offset_time{-0.0});
    if (!bisector.max_offset.has_value())
    {
        ADD_FAILURE() << "no offset where -0 was stored";
        return;
    }
    EXPECT_TRUE(have_same_bits("stored", "-0", bisector.max_offset->value, -0.0));
}

// Events 15: the first bisectors are born in exterior id order, each at its own node, and linked as one ring per loop.
void check_first_bisectors(first_bisector_row const& row)
{
    solver_state state = row.make_state();
    int const exterior_count = state.graph.num_exterior_nodes;
    skeleton_solver::detail::initialise_wavefront(state);
    ASSERT_EQ(state.graph.interior_edges.size(), row.expected.size());
    EXPECT_EQ(state.accepted.size(), state.graph.edges.size());
    EXPECT_EQ(state.wavefront.size(), state.graph.edges.size());
    for (std::size_t index = 0; index < row.expected.size(); ++index)
    {
        first_bisector const& want = row.expected[index];
        EXPECT_EQ(want.id, exterior_count + static_cast<int>(index));
        interior_edge const& born = state.graph.interior_edges[index];
        EXPECT_EQ(born.edge_id.value, want.id);
        EXPECT_EQ(born.clockwise_parent.value.value, want.clockwise_parent);
        EXPECT_EQ(born.widdershins_parent.value.value, want.widdershins_parent);
        EXPECT_EQ(state.graph.edges[static_cast<std::size_t>(want.id)].source.value, want.clockwise_parent);
        EXPECT_FALSE(state.accepted[static_cast<std::size_t>(want.id)]);
        EXPECT_EQ(state.graph.nodes[static_cast<std::size_t>(want.clockwise_parent)].out_edges.value.back().value,
                  want.id);
        EXPECT_EQ(number_link(state.wavefront[static_cast<std::size_t>(want.id)].clockwise.value),
                  want.clockwise_neighbour);
        EXPECT_EQ(number_link(state.wavefront[static_cast<std::size_t>(want.id)].widdershins.value),
                  want.widdershins_neighbour);
    }
}
}
