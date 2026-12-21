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

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::interior_edge;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::clockwise_basis;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::get_node;
using skeleton_solver::detail::make_solver_state;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::sine_bar;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::to_edge_id;
using skeleton_solver::detail::widdershins_basis;

struct bisector_basis_row
{
    std::string name;
    prepared_boundary boundary;
    bisection born;
    vector2 expected;
    bool is_reflex;
};

// The square's corner with the clockwise parent's basis (1, 0) and the widdershins parent's as given.
struct bisector_zero_rate_row
{
    std::string name;
    widdershins_basis widdershins;
    sine_bar resolution;
    vector2 expected;
};

void check_basis(bisector_basis_row const& row);
void check_zero_rate(bisector_zero_rate_row const& row);
void check_birth_writes_edge_node_and_slots();
void check_accepted_parent_changes_nothing(exterior_id accepted_wall);
void check_sound_parents_bear_the_bisector();

[[nodiscard]] std::vector<bisector_basis_row> make_basis_rows();
[[nodiscard]] std::vector<bisector_zero_rate_row> make_zero_rate_rows();

void add_bisector_birth_rows()
{
    for (bisector_basis_row const& row : make_basis_rows())
    {
        add_test("skeleton.solve_stages.bisectors.basis." + row.name, [row] { check_basis(row); });
    }
    for (bisector_zero_rate_row const& row : make_zero_rate_rows())
    {
        add_test("skeleton.solve_stages.bisectors.zero_rate." + row.name, [row] { check_zero_rate(row); });
    }
    add_test("skeleton.solve_stages.bisectors.birth.writes_edge_node_and_slots",
             check_birth_writes_edge_node_and_slots);
    add_test("skeleton.solve_stages.bisectors.bear.accepted_clockwise_parent_changes_nothing",
             [] { check_accepted_parent_changes_nothing(exterior_id{0}); });
    add_test("skeleton.solve_stages.bisectors.bear.accepted_widdershins_parent_changes_nothing",
             [] { check_accepted_parent_changes_nothing(exterior_id{3}); });
    add_test("skeleton.solve_stages.bisectors.bear.sound_parents_bear_the_bisector",
             check_sound_parents_bear_the_bisector);
}

// Events 10 and 12: the L's sum is negated into the L, the square's is kept, and in the weighted quadrilateral each
// basis takes the other parent's weight, giving (-0.8, 0.6) + 0.2 * (0, 1), where exchanged weights would give
// (-0.16, 1.12).
std::vector<bisector_basis_row> make_basis_rows()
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

void check_basis(bisector_basis_row const& row)
{
    solver_state state = make_solver_state(row.boundary);
    edge_id const id = skeleton_solver::detail::create_bisector(state, row.born);
    expect_basis_near(get_edge(state.graph, id).basis, row.expected);
    EXPECT_EQ(skeleton_solver::detail::is_reflex(state.graph, id), row.is_reflex);
}

std::vector<bisector_zero_rate_row> make_zero_rate_rows()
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
             .expected = point(1, -5e-10)},
            {.name = "rate_between_the_two_bars_is_negated",
             .widdershins = widdershins_basis{point(-1, -1e-7)},
             .resolution = sine_bar{1e-6},
             .expected = point(-0.9999999999999988, -5e-8)}};
}

void check_zero_rate(bisector_zero_rate_row const& row)
{
    solver_state state = make_state_with_parent_bases(make_solver_state(make_square_boundary()),
                                                      clockwise_basis{point(1, 0)}, row.widdershins, row.resolution);
    edge_id const id = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    expect_basis_near(get_edge(state.graph, id).basis, row.expected);
}

// Node 7's decisions 14 and 19: the birth's record, slots and sentinel length.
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
void check_accepted_parent_changes_nothing(exterior_id accepted_wall)
{
    solver_state state = make_solver_state(make_square_boundary());
    state.accepted[skeleton_solver::detail::to_slot(to_edge_id(accepted_wall))] = true;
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
    EXPECT_EQ(expect_value(result).value, 4);
    EXPECT_EQ(state.graph.interior_edges.size(), 1U);
    EXPECT_EQ(state.accepted.size(), 5U);
}
}
