#include "arrival.h"
#include "arrivals.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solve_stages_secondary_bisector.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::ray_distance;
using skeleton_solver::detail::solver_state;

// A primary bisector whose basis is (basis_x, 1) against wall 0's basis (0, 1), so that its rate is basis_x.
struct travel_row
{
    std::string name;
    double basis_x;
    double along;
    double expected_distance;
};

void check_source_offsets();
void check_worked_cross();
void check_travel(travel_row const& row);
void check_zero_source_plus_negative_zero_travel_signed_zero();
void check_secondary_source_offset_and_travel();
void check_secondary_source_offset_from_parent_source();
void check_weight_is_clockwise_parents();
void check_birth_arrivals();
void check_node_birth_arrival();

[[nodiscard]] edge_id add_slow_wall_bisector(solver_state& state);
// The arrival a result holds; where it holds none, the row fails and the arrival is NaN.
[[nodiscard]] arrival unwrap_arrival(std::optional<arrival> found);

void add_arrival_construction_rows()
{
    add_test("skeleton.solve_stages.arrivals.source_offsets", check_source_offsets);
    add_test("skeleton.solve_stages.arrivals.worked_cross", check_worked_cross);
    std::vector<travel_row> const travel_rows{
        {.name = "rate_at_bar_is_substituted_by_zero", .basis_x = 0x1p-50, .along = 0x1p50, .expected_distance = 0},
        {.name = "rate_above_bar_travels", .basis_x = 0x1p-49, .along = 0x1p50, .expected_distance = 2},
        {.name = "exact_zero_rate_is_zero", .basis_x = 0, .along = 7, .expected_distance = 0},
        {.name = "positive_rate", .basis_x = 0.5, .along = 4, .expected_distance = 2},
        {.name = "negative_rate", .basis_x = -0.5, .along = 4, .expected_distance = -2},
        {.name = "infinite_along_travels_infinitely",
         .basis_x = 0.5,
         .along = positive_infinity,
         .expected_distance = positive_infinity},
        {.name = "infinite_along_at_negative_rate_is_negative",
         .basis_x = -0.5,
         .along = positive_infinity,
         .expected_distance = -positive_infinity},
        {.name = "infinite_along_at_zero_rate_is_zero",
         .basis_x = 0,
         .along = positive_infinity,
         .expected_distance = 0}};
    for (travel_row const& row : travel_rows)
    {
        add_test("skeleton.solve_stages.arrivals.travel." + row.name, [row] { check_travel(row); });
    }
    add_test("skeleton.solve_stages.arrivals.zero_source_plus_negative_zero_travel_is_zero_signed_zero",
             check_zero_source_plus_negative_zero_travel_signed_zero);
    add_test("skeleton.solve_stages.arrivals.secondary_source_offset_and_travel",
             check_secondary_source_offset_and_travel);
    add_test("skeleton.solve_stages.arrivals.secondary_source_offset_from_parent_source",
             check_secondary_source_offset_from_parent_source);
    add_test("skeleton.solve_stages.arrivals.weight_is_clockwise_parents", check_weight_is_clockwise_parents);
    add_test("skeleton.solve_stages.arrivals.birth_arrivals", check_birth_arrivals);
    add_test("skeleton.solve_stages.arrivals.node_birth_arrival", check_node_birth_arrival);
}

// The weighted quadrilateral's node 3, between wall 3, whose weight is 0.2, and wall 2.
edge_id add_slow_wall_bisector(solver_state& state)
{
    return add_hand_bisector(state, hand_bisector{.source = node_id{3},
                                                  .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                                  .widdershins_parent = widdershins_parent_id{edge_id{2}},
                                                  .basis = point(0.5, 0.5)});
}

arrival unwrap_arrival(std::optional<arrival> found)
{
    if (!found.has_value())
    {
        ADD_FAILURE() << "no arrival where one was expected";
        return make_arrival(not_a_number, not_a_number);
    }
    return *found;
}

// A primary bisector's source offset is +0; a secondary one's is the cross of the unit separation with the wall's
// basis, times the separation, so a separation (3, 4) of length 5 gives 3 and its mirror -3.
void check_source_offsets()
{
    solver_state state = make_square_state_with_bisectors(1);
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, edge_id{4}), 0.0, "primary");
    edge_id const ahead = add_secondary_bisector(state, skeleton_solver::detail::ray_source{point(3, 4)},
                                                 skeleton_solver::detail::ray_basis{point(0.5, 0.5)});
    edge_id const behind = add_secondary_bisector(state, skeleton_solver::detail::ray_source{point(-3, -4)},
                                                  skeleton_solver::detail::ray_basis{point(0.5, 0.5)});
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, ahead), 3.0, "secondary ahead");
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, behind), -3.0, "secondary behind");
}

// Events 83 through the source offset: the separation's basis first, the wall's second. The first separation is the
// bisector (d, d) against wall 0's basis (0, 1), and the second exchanges the two.
void check_worked_cross()
{
    solver_state state = make_square_state_with_bisectors(0);
    edge_id const diagonal =
        add_secondary_bisector(state, skeleton_solver::detail::ray_source{point(diagonal_unit, diagonal_unit)},
                               skeleton_solver::detail::ray_basis{point(0.5, 0.5)});
    edge_id const upright = add_secondary_bisector(state, skeleton_solver::detail::ray_source{point(0, 1)},
                                                   skeleton_solver::detail::ray_basis{point(0.5, 0.5)});
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, diagonal), diagonal_unit,
                "bisector against wall");
    state.graph =
        make_scene_with_wall_basis(state.graph, skeleton_solver::exterior_id{0}, point(diagonal_unit, diagonal_unit));
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, upright), -diagonal_unit,
                "wall against bisector");
}

void check_travel(travel_row const& row)
{
    solver_state state = make_square_state_with_bisectors(0);
    edge_id const bisector = add_hand_bisector(state, make_vertex_zero_bisector(point(row.basis_x, 1)));
    arrival const made = skeleton_solver::detail::make_arrival(state.graph, bisector, ray_distance{row.along});
    expect_bits(made.distance.value, row.expected_distance, "distance");
}

// The source is +0 and the travel is -0, so the sum is +0: the addition is always made.
void check_zero_source_plus_negative_zero_travel_signed_zero()
{
    solver_state state = make_square_state_with_bisectors(1);
    arrival const made = skeleton_solver::detail::make_arrival(state.graph, edge_id{4}, ray_distance{-0.0});
    expect_bits(made.distance.value, 0.0, "distance");
}

void check_secondary_source_offset_and_travel()
{
    solver_state state = make_square_state_with_bisectors(0);
    edge_id const bisector = add_secondary_bisector(state, skeleton_solver::detail::ray_source{point(3, 4)},
                                                    skeleton_solver::detail::ray_basis{point(0.5, 0.5)});
    arrival const made = skeleton_solver::detail::make_arrival(state.graph, bisector, ray_distance{4.0});
    expect_bits(made.distance.value, 5.0, "distance");
}

// The parent is wall 2, whose source is (2, 2), and the separation from it is (2, 5) against its basis (0, -1). The
// cross is taken on the unit separation and then scaled, which is one ulp off the raw cross -2.
void check_secondary_source_offset_from_parent_source()
{
    solver_state state = make_square_state_with_bisectors(0);
    node_id const source = add_hand_node(state.graph, point(4, 7));
    edge_id const bisector =
        add_hand_bisector(state, hand_bisector{.source = source,
                                               .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{1}},
                                               .basis = point(0.5, 0.5)});
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, bisector), -1.9999999999999998, "offset");
}

// Wall 3 of the weighted quadrilateral has the weight 0.2, and the others 1.
void check_weight_is_clockwise_parents()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_weighted_boundary());
    edge_id const bisector = add_slow_wall_bisector(state);
    arrival const made = skeleton_solver::detail::make_arrival(state.graph, bisector, ray_distance{4.0});
    expect_bits(made.weight.value, 0.2, "weight");
    expect_bits(made.distance.value, 2.8, "distance");
}

void check_birth_arrivals()
{
    solver_state state = make_square_state_with_bisectors(1);
    expect_same_arrival(skeleton_solver::detail::make_birth_arrival(state.graph, edge_id{4}), make_arrival(0.0, 1));
    edge_id const secondary = add_secondary_bisector(state, skeleton_solver::detail::ray_source{point(3, 4)},
                                                     skeleton_solver::detail::ray_basis{point(0.5, 0.5)});
    expect_same_arrival(skeleton_solver::detail::make_birth_arrival(state.graph, secondary), make_arrival(3, 1));
    solver_state weighted = skeleton_solver::detail::make_solver_state(make_weighted_boundary());
    edge_id const slow = add_slow_wall_bisector(weighted);
    expect_same_arrival(skeleton_solver::detail::make_birth_arrival(weighted.graph, slow), make_arrival(0.0, 0.2));
}

// An exterior node is at distance 0 and weight 1, whatever its wall's weight; an interior node takes its first outgoing
// interior edge, after the exterior ones; one with none has no birth arrival.
void check_node_birth_arrival()
{
    solver_state state = make_square_state_with_bisectors(1);
    std::optional<arrival> const exterior = skeleton_solver::detail::find_node_birth_arrival(state.graph, node_id{2});
    expect_same_arrival(unwrap_arrival(exterior), make_arrival(0.0, 1.0));
    solver_state const weighted = skeleton_solver::detail::make_solver_state(make_weighted_boundary());
    std::optional<arrival> const slow = skeleton_solver::detail::find_node_birth_arrival(weighted.graph, node_id{3});
    expect_same_arrival(unwrap_arrival(slow), make_arrival(0.0, 1.0));
    node_id const dated = add_hand_node(state.graph, point(1, 1)); // the first id past the exterior nodes
    edge_id const secondary = add_secondary_bisector(state, skeleton_solver::detail::ray_source{point(3, 4)},
                                                     skeleton_solver::detail::ray_basis{point(0.5, 0.5)});
    std::vector<edge_id>& out_edges = skeleton_solver::detail::get_node(state.graph, dated).out_edges.value;
    out_edges = {edge_id{1}, secondary, edge_id{4}};
    std::optional<arrival> const born = skeleton_solver::detail::find_node_birth_arrival(state.graph, dated);
    expect_same_arrival(unwrap_arrival(born), make_arrival(3, 1));
    out_edges = {edge_id{1}};
    EXPECT_FALSE(skeleton_solver::detail::find_node_birth_arrival(state.graph, dated).has_value());
    out_edges = {};
    EXPECT_FALSE(skeleton_solver::detail::find_node_birth_arrival(state.graph, dated).has_value());
}
}
