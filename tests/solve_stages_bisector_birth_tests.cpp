#include "bisection.h"
#include "boundary.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "solve_stages_bisector_scenes.h"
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

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::interior_edge;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::get_node;
using skeleton_solver::detail::make_solver_state;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::sine_bar;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::widdershins_basis;

// The expected bases are hand-written decimals, and 0.7071067811865476 is the rounded 1 / sqrt(2).
constexpr double decimal_tolerance = 1e-15;

struct bisector_basis_row
{
    std::string name;
    prepared_boundary boundary;
    bisection born;
    vector2 expected;
    bool is_reflex;
};

// Walls 0 and 3 of the square, the clockwise wall's basis (1, 0) and the widdershins wall's as given, at the
// resolution.
struct bisector_zero_rate_row
{
    std::string name;
    widdershins_basis widdershins;
    sine_bar resolution;
    vector2 expected;
};

// A first bisector as the first rings number it: its parents and its neighbours.
struct first_bisector
{
    clockwise_parent_id clockwise_parent;
    widdershins_parent_id widdershins_parent;
    clockwise_number clockwise_neighbour;
    widdershins_number widdershins_neighbour;
};

struct bisector_first_row
{
    std::string name;
    solver_state scene;
    std::vector<first_bisector> expected;
};

struct bisector_hole_row
{
    std::string name;
    edge_id id;
    vector2 basis;
    bool is_reflex;
    double max_offset;
};

void check_bisector_basis(bisector_basis_row const& row);
void check_bisector_zero_rate(bisector_zero_rate_row const& row);
void check_birth_writes_edge_node_and_slots();
void check_accepted_parent_changes_nothing(edge_id accepted_wall);
void check_sound_parents_bear_the_bisector();
void check_first_bisectors(bisector_first_row const& row);
void check_hole_bisector(bisector_hole_row const& row);

[[nodiscard]] std::vector<bisector_basis_row> make_bisector_basis_rows();
[[nodiscard]] std::vector<bisector_zero_rate_row> make_bisector_zero_rate_rows();
[[nodiscard]] std::vector<bisector_first_row> make_first_bisector_rows();
[[nodiscard]] std::vector<bisector_hole_row> make_hole_bisector_rows();
void expect_bisector_basis_near(vector2 actual, vector2 expected, std::string_view what);

void add_bisector_birth_rows()
{
    for (bisector_basis_row const& row : make_bisector_basis_rows())
    {
        add_test("skeleton.solve_stages.bisectors.basis." + row.name, [row] { check_bisector_basis(row); });
    }
    for (bisector_zero_rate_row const& row : make_bisector_zero_rate_rows())
    {
        add_test("skeleton.solve_stages.bisectors.zero_rate." + row.name, [row] { check_bisector_zero_rate(row); });
    }
    add_test("skeleton.solve_stages.bisectors.birth.writes_edge_node_and_slots",
             check_birth_writes_edge_node_and_slots);
    add_test("skeleton.solve_stages.bisectors.bear.accepted_clockwise_parent_changes_nothing",
             [] { check_accepted_parent_changes_nothing(edge_id{0}); });
    add_test("skeleton.solve_stages.bisectors.bear.accepted_widdershins_parent_changes_nothing",
             [] { check_accepted_parent_changes_nothing(edge_id{3}); });
    add_test("skeleton.solve_stages.bisectors.bear.sound_parents_bear_the_bisector",
             check_sound_parents_bear_the_bisector);
    for (bisector_first_row const& row : make_first_bisector_rows())
    {
        add_test("skeleton.solve_stages.bisectors.first." + row.name, [row] { check_first_bisectors(row); });
    }
    for (bisector_hole_row const& row : make_hole_bisector_rows())
    {
        add_test("skeleton.solve_stages.bisectors.first." + row.name, [row] { check_hole_bisector(row); });
    }
}

void expect_bisector_basis_near(vector2 actual, vector2 expected, std::string_view what)
{
    EXPECT_NEAR(actual.x, expected.x, decimal_tolerance) << what << ".x";
    EXPECT_NEAR(actual.y, expected.y, decimal_tolerance) << what << ".y";
}

// Events 10 and 12. The L's vertex 3 has walls 3 (clockwise, basis (1, 0)) and 2 (widdershins, basis (0, -1)), so the
// sum is (1, 1), the rate -0.707 and the basis (-0.707, -0.707), into the L, which makes it reflex. The square's vertex
// 0 has the rate +0.707 and keeps its sum. In the weighted quadrilateral wall 3 has the weight 0.2 and the basis
// (-0.8, 0.6) and wall 2 the weight 1 and the basis (0, -1): each basis takes the other parent's weight, so the sum is
// (-0.8, 0.6) + 0.2 * (0, 1) = (-0.8, 0.8), and with the weights exchanged it would be (-0.16, 1.12).
std::vector<bisector_basis_row> make_bisector_basis_rows()
{
    bisection const at_vertex_3{.clockwise_parent = clockwise_parent_id{edge_id{3}},
                                .widdershins_parent = widdershins_parent_id{edge_id{2}},
                                .source = node_id{3}};
    return {{.name = "l_vertex_3_is_negated_into_the_l",
             .boundary = make_l_boundary(),
             .born = at_vertex_3,
             .expected = point(-diagonal_unit, -diagonal_unit),
             .is_reflex = true},
            {.name = "square_vertex_0_keeps_its_sum",
             .boundary = make_square_boundary(),
             .born = make_corner_bisection(),
             .expected = point(diagonal_unit, diagonal_unit),
             .is_reflex = false},
            {.name = "weights_are_each_parents_own",
             .boundary = make_weighted_boundary(),
             .born = at_vertex_3,
             .expected = point(-diagonal_unit, diagonal_unit),
             .is_reflex = false}};
}

void check_bisector_basis(bisector_basis_row const& row)
{
    solver_state state = make_solver_state(row.boundary);
    edge_id const id = skeleton_solver::detail::create_bisector(state, row.born);
    expect_bisector_basis_near(get_edge(state.graph, id).basis, row.expected, "basis");
    EXPECT_EQ(skeleton_solver::detail::is_reflex(state.graph, id), row.is_reflex);
}

std::vector<bisector_zero_rate_row> make_bisector_zero_rate_rows()
{
    return {{.name = "anti_parallel_takes_the_clockwise_parents_basis",
             .widdershins = widdershins_basis{point(-1, 0)},
             .resolution = sine_bar{1e-6},
             .expected = point(1, 0)},
            {.name = "resolved_clockwise_turn_is_negated",
             .widdershins = widdershins_basis{point(-1, -1e-9)},
             .resolution = sine_bar{1e-12},
             .expected = point(-1, -5e-10)},
            {.name = "turn_within_the_resolution_is_kept",
             .widdershins = widdershins_basis{point(-1, -1e-9)},
             .resolution = sine_bar{1e-6},
             .expected = point(1, 5e-10)},
            {.name = "widdershins_turn_is_kept",
             .widdershins = widdershins_basis{point(-1, 1e-9)},
             .resolution = sine_bar{1e-12},
             .expected = point(1, -5e-10)}};
}

void check_bisector_zero_rate(bisector_zero_rate_row const& row)
{
    solver_state state = make_solver_state(make_square_boundary());
    get_edge(state.graph, edge_id{0}).basis = point(1, 0);
    get_edge(state.graph, edge_id{3}).basis = row.widdershins.value;
    state.tolerances.resolution = row.resolution;
    edge_id const id = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    expect_bisector_basis_near(get_edge(state.graph, id).basis, row.expected, "basis");
}

// Events 19 and node 7 14: the record, the edge, the node's out-edge, the slots and the sentinel length of a birth.
void check_birth_writes_edge_node_and_slots()
{
    solver_state state = make_solver_state(make_square_boundary());
    edge_id const first = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    edge_id const second = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    EXPECT_EQ(first.value, 4);
    EXPECT_EQ(second.value, 5);
    EXPECT_EQ(state.graph.edges.size(), 6U);
    EXPECT_EQ(state.graph.interior_edges.size(), 2U);
    EXPECT_EQ(state.accepted.size(), 6U);
    EXPECT_EQ(state.wavefront.size(), 6U);
    EXPECT_FALSE(state.accepted[skeleton_solver::detail::to_slot(first)]);
    EXPECT_FALSE(state.accepted[skeleton_solver::detail::to_slot(second)]);
    expect_links(state, second, clockwise_number{-1}, widdershins_number{-1});
    EXPECT_EQ(get_edge(state.graph, second).source.value, 0);
    EXPECT_FALSE(get_edge(state.graph, second).target.has_value());
    EXPECT_EQ(list_ids(get_node(state.graph, node_id{0}).out_edges.value), (std::vector<int>{0, 4, 5}));
    interior_edge const& born = get_interior_edge(state.graph, second);
    EXPECT_EQ(born.edge_id.value, 5);
    EXPECT_EQ(born.clockwise_parent.value.value, 0);
    EXPECT_EQ(born.widdershins_parent.value.value, 3);
    expect_bits(born.length.value, skeleton_solver::detail::largest_finite_double, "length");
    EXPECT_FALSE(born.culled);
}

// Events 9: the failure changes nothing, whichever parent is accepted.
void check_accepted_parent_changes_nothing(edge_id accepted_wall)
{
    solver_state state = make_solver_state(make_square_boundary());
    state.accepted[skeleton_solver::detail::to_slot(accepted_wall)] = true;
    solver_state const before = state;
    skeleton_solver::detail::step_result<edge_id> const result =
        skeleton_solver::detail::bear_bisector(state, make_corner_bisection());
    expect_failure(result, skeleton_solver::detail::step_failure_kind::accepted_parent);
    expect_same_graph(state.graph, before.graph);
    EXPECT_EQ(state.accepted, before.accepted);
    EXPECT_EQ(state.wavefront.size(), before.wavefront.size());
}

void check_sound_parents_bear_the_bisector()
{
    solver_state state = make_solver_state(make_square_boundary());
    skeleton_solver::detail::step_result<edge_id> const result =
        skeleton_solver::detail::bear_bisector(state, make_corner_bisection());
    EXPECT_EQ(expect_value(result, edge_id{-1}).value, 4);
    EXPECT_EQ(state.graph.interior_edges.size(), 1U);
    EXPECT_EQ(state.accepted.size(), 5U);
}

// Events 15: the first bisectors are born in exterior id order, each at its own node, and linked as one ring per loop.
std::vector<bisector_first_row> make_first_bisector_rows()
{
    return {{.name = "square",
             .scene = make_solver_state(make_square_boundary()),
             .expected = {{.clockwise_parent = clockwise_parent_id{edge_id{0}},
                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .clockwise_neighbour = clockwise_number{5},
                           .widdershins_neighbour = widdershins_number{7}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{1}},
                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                           .clockwise_neighbour = clockwise_number{6},
                           .widdershins_neighbour = widdershins_number{4}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{2}},
                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                           .clockwise_neighbour = clockwise_number{7},
                           .widdershins_neighbour = widdershins_number{5}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{3}},
                           .widdershins_parent = widdershins_parent_id{edge_id{2}},
                           .clockwise_neighbour = clockwise_number{4},
                           .widdershins_neighbour = widdershins_number{6}}}},
            {.name = "l",
             .scene = make_solver_state(make_l_boundary()),
             .expected = {{.clockwise_parent = clockwise_parent_id{edge_id{0}},
                           .widdershins_parent = widdershins_parent_id{edge_id{5}},
                           .clockwise_neighbour = clockwise_number{7},
                           .widdershins_neighbour = widdershins_number{11}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{1}},
                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                           .clockwise_neighbour = clockwise_number{8},
                           .widdershins_neighbour = widdershins_number{6}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{2}},
                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                           .clockwise_neighbour = clockwise_number{9},
                           .widdershins_neighbour = widdershins_number{7}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{3}},
                           .widdershins_parent = widdershins_parent_id{edge_id{2}},
                           .clockwise_neighbour = clockwise_number{10},
                           .widdershins_neighbour = widdershins_number{8}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{4}},
                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .clockwise_neighbour = clockwise_number{11},
                           .widdershins_neighbour = widdershins_number{9}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{5}},
                           .widdershins_parent = widdershins_parent_id{edge_id{4}},
                           .clockwise_neighbour = clockwise_number{6},
                           .widdershins_neighbour = widdershins_number{10}}}},
            {.name = "two_loops",
             .scene = make_solver_state(make_holed_boundary()),
             .expected = {{.clockwise_parent = clockwise_parent_id{edge_id{0}},
                           .widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .clockwise_neighbour = clockwise_number{9},
                           .widdershins_neighbour = widdershins_number{11}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{1}},
                           .widdershins_parent = widdershins_parent_id{edge_id{0}},
                           .clockwise_neighbour = clockwise_number{10},
                           .widdershins_neighbour = widdershins_number{8}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{2}},
                           .widdershins_parent = widdershins_parent_id{edge_id{1}},
                           .clockwise_neighbour = clockwise_number{11},
                           .widdershins_neighbour = widdershins_number{9}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{3}},
                           .widdershins_parent = widdershins_parent_id{edge_id{2}},
                           .clockwise_neighbour = clockwise_number{8},
                           .widdershins_neighbour = widdershins_number{10}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{4}},
                           .widdershins_parent = widdershins_parent_id{edge_id{7}},
                           .clockwise_neighbour = clockwise_number{13},
                           .widdershins_neighbour = widdershins_number{15}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{5}},
                           .widdershins_parent = widdershins_parent_id{edge_id{4}},
                           .clockwise_neighbour = clockwise_number{14},
                           .widdershins_neighbour = widdershins_number{12}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{6}},
                           .widdershins_parent = widdershins_parent_id{edge_id{5}},
                           .clockwise_neighbour = clockwise_number{15},
                           .widdershins_neighbour = widdershins_number{13}},
                          {.clockwise_parent = clockwise_parent_id{edge_id{7}},
                           .widdershins_parent = widdershins_parent_id{edge_id{6}},
                           .clockwise_neighbour = clockwise_number{12},
                           .widdershins_neighbour = widdershins_number{14}}}}};
}

void check_first_bisectors(bisector_first_row const& row)
{
    solver_state state = row.scene;
    int const exterior_count = state.graph.num_exterior_nodes;
    skeleton_solver::detail::initialise_wavefront(state);
    ASSERT_EQ(state.graph.interior_edges.size(), row.expected.size());
    EXPECT_EQ(state.accepted.size(), state.graph.edges.size());
    EXPECT_EQ(state.wavefront.size(), state.graph.edges.size());
    for (std::size_t index = 0; index < row.expected.size(); ++index)
    {
        first_bisector const& want = row.expected[index];
        edge_id const id{exterior_count + static_cast<int>(index)};
        interior_edge const& born = get_interior_edge(state.graph, id);
        EXPECT_EQ(born.edge_id.value, id.value);
        EXPECT_EQ(born.clockwise_parent.value.value, want.clockwise_parent.value.value);
        EXPECT_EQ(born.widdershins_parent.value.value, want.widdershins_parent.value.value);
        EXPECT_EQ(get_edge(state.graph, id).source.value, want.clockwise_parent.value.value);
        EXPECT_FALSE(state.accepted[skeleton_solver::detail::to_slot(id)]);
        EXPECT_EQ(get_node(state.graph, get_edge(state.graph, id).source).out_edges.value.back().value, id.value);
        expect_links(state, id, want.clockwise_neighbour, want.widdershins_neighbour);
    }
}

// The rectangle 10 x 8 with the hole (4, 3) to (6, 5), the first bisectors 8 to 11 at the outline's corners and 12 to
// 15 at the hole's. From the corner (0, 0) the bisector meets the hole's wall at x = 4 at the time 4, before its wall
// at y = 5 (the time 5) and the outline's at y = 8 (the time 8). From the hole's corner (4, 3) the bisector runs away
// from the hole, into the region, so it is reflex, and meets the outline's wall at y = 0 at the time 3.
std::vector<bisector_hole_row> make_hole_bisector_rows()
{
    return {{.name = "hole_wall_bounds_an_outline_bisector",
             .id = edge_id{8},
             .basis = point(diagonal_unit, diagonal_unit),
             .is_reflex = false,
             .max_offset = 4.0},
            {.name = "hole_corner_points_away_from_the_hole",
             .id = edge_id{12},
             .basis = point(-diagonal_unit, -diagonal_unit),
             .is_reflex = true,
             .max_offset = 3.0}};
}

void check_hole_bisector(bisector_hole_row const& row)
{
    solver_state state = make_solver_state(make_wide_holed_boundary());
    skeleton_solver::detail::initialise_wavefront(state);
    expect_bisector_basis_near(get_edge(state.graph, row.id).basis, row.basis, "basis");
    EXPECT_EQ(skeleton_solver::detail::is_reflex(state.graph, row.id), row.is_reflex);
    expect_max_offset_near(get_interior_edge(state.graph, row.id).max_offset, row.max_offset);
}
}
