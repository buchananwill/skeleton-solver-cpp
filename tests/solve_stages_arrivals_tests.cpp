#include "arrival.h"
#include "arrivals.h"
#include "geometry_roles.h"
#include "same_bits.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "test_registry.h"
#include "vector_math.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::arrival_order;
using skeleton_solver::detail::ray_distance;
using skeleton_solver::detail::simultaneity_window_length;
using skeleton_solver::detail::solver_state;

constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();

struct compare_row
{
    std::string name;
    arrival first;
    arrival second;
    double window;
    arrival_order expected;
};

struct later_row
{
    std::string name;
    arrival first;
    arrival second;
    bool is_expected_first;
};

struct moment_row
{
    std::string name;
    arrival first;
    arrival second;
    bool is_expected_shared;
};

// A primary bisector whose basis is (basis_x, 1) against wall 0's basis (0, 1), so that its rate is basis_x.
struct travel_row
{
    std::string name;
    double basis_x;
    double along;
    double expected_distance;
};

void check_compare(compare_row const& row);
void check_worked_comparison();
void check_sort_keeps_exact_ties();
void check_later(later_row const& row);
void check_source_offsets();
void check_worked_cross();
void check_travel(travel_row const& row);
void check_zero_source_plus_negative_zero_travel_signed_zero();
void check_secondary_source_offset_and_travel();
void check_weight_is_clockwise_parents();
void check_birth_arrivals();
void check_node_birth_arrival();
void check_share_moment(moment_row const& row);

[[nodiscard]] arrival make_test_arrival(double distance, double weight);
[[nodiscard]] edge_id add_secondary_bisector(solver_state& state, vector2 position);
void expect_bits(double actual, double expected, std::string_view what);
void expect_same_arrival(arrival actual, arrival expected);
// The arrival a result holds; where it holds none, the row fails and the arrival is NaN.
[[nodiscard]] arrival unwrap_arrival(std::optional<arrival> const& found);

void add_arrivals_rows()
{
    constexpr double ulp_gap = 0x1p-52;
    add_test("skeleton.solve_stages.arrivals.compare.worked_earlier", check_worked_comparison);
    std::vector<compare_row> const compare_rows{{.name = "unit_weights_inside_window_same",
                                                 .first = make_test_arrival(1, 1),
                                                 .second = make_test_arrival(1.25, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::same},
                                                {.name = "unit_weights_at_window_earlier",
                                                 .first = make_test_arrival(1, 1),
                                                 .second = make_test_arrival(1.5, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::earlier},
                                                {.name = "unit_weights_beyond_window_earlier",
                                                 .first = make_test_arrival(1, 1),
                                                 .second = make_test_arrival(1.75, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::earlier},
                                                {.name = "weighted_at_bar_of_slower_weight_later",
                                                 .first = make_test_arrival(2, 2),
                                                 .second = make_test_arrival(1.5, 4),
                                                 .window = 2.5,
                                                 .expected = arrival_order::later},
                                                {.name = "weighted_inside_bar_same",
                                                 .first = make_test_arrival(2, 2),
                                                 .second = make_test_arrival(1.5, 4),
                                                 .window = 2.75,
                                                 .expected = arrival_order::same},
                                                {.name = "weighted_outside_bar_later",
                                                 .first = make_test_arrival(2, 2),
                                                 .second = make_test_arrival(1.5, 4),
                                                 .window = 2.25,
                                                 .expected = arrival_order::later},
                                                {.name = "weighted_at_bar_exchanged_earlier",
                                                 .first = make_test_arrival(1.5, 4),
                                                 .second = make_test_arrival(2, 2),
                                                 .window = 2.5,
                                                 .expected = arrival_order::earlier},
                                                {.name = "exact_zero_difference_same",
                                                 .first = make_test_arrival(2, 1),
                                                 .second = make_test_arrival(2, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::same},
                                                {.name = "one_ulp_at_window_zero_earlier",
                                                 .first = make_test_arrival(1, 1),
                                                 .second = make_test_arrival(1 + ulp_gap, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::earlier},
                                                {.name = "zero_and_negative_zero_are_same_signed_zero",
                                                 .first = make_test_arrival(0.0, 1),
                                                 .second = make_test_arrival(-0.0, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::same},
                                                {.name = "negative_zero_and_zero_are_same_signed_zero",
                                                 .first = make_test_arrival(-0.0, 1),
                                                 .second = make_test_arrival(0.0, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::same},
                                                {.name = "first_distance_is_later_nan",
                                                 .first = make_test_arrival(not_a_number, 1),
                                                 .second = make_test_arrival(1, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::later},
                                                {.name = "second_distance_is_later_nan",
                                                 .first = make_test_arrival(1, 1),
                                                 .second = make_test_arrival(not_a_number, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::later},
                                                {.name = "weight_is_later_nan",
                                                 .first = make_test_arrival(1, not_a_number),
                                                 .second = make_test_arrival(1, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::later}};
    for (compare_row const& row : compare_rows)
    {
        add_test("skeleton.solve_stages.arrivals.compare." + row.name, [row] { check_compare(row); });
    }
    add_test("skeleton.solve_stages.arrivals.sort_at_window_zero_keeps_exact_ties", check_sort_keeps_exact_ties);
    std::vector<later_row> const later_rows{{.name = "equal_keeps_first",
                                             .first = make_test_arrival(2, 2),
                                             .second = make_test_arrival(1, 1),
                                             .is_expected_first = true},
                                            {.name = "greater_first",
                                             .first = make_test_arrival(3, 1),
                                             .second = make_test_arrival(1, 1),
                                             .is_expected_first = true},
                                            {.name = "greater_second",
                                             .first = make_test_arrival(1, 1),
                                             .second = make_test_arrival(3, 2),
                                             .is_expected_first = false},
                                            {.name = "first_distance_is_second_nan",
                                             .first = make_test_arrival(not_a_number, 1),
                                             .second = make_test_arrival(1, 1),
                                             .is_expected_first = false},
                                            {.name = "second_distance_is_second_nan",
                                             .first = make_test_arrival(1, 1),
                                             .second = make_test_arrival(not_a_number, 1),
                                             .is_expected_first = false}};
    for (later_row const& row : later_rows)
    {
        add_test("skeleton.solve_stages.arrivals.later." + row.name, [row] { check_later(row); });
    }
    add_test("skeleton.solve_stages.arrivals.source_offsets", check_source_offsets);
    add_test("skeleton.solve_stages.arrivals.worked_cross", check_worked_cross);
    std::vector<travel_row> const travel_rows{
        {.name = "rate_at_bar_is_substituted_by_zero", .basis_x = 0x1p-50, .along = 0x1p50, .expected_distance = 0},
        {.name = "rate_above_bar_travels", .basis_x = 0x1p-49, .along = 0x1p50, .expected_distance = 2},
        {.name = "exact_zero_rate_is_zero", .basis_x = 0, .along = 7, .expected_distance = 0},
        {.name = "positive_rate", .basis_x = 0.5, .along = 4, .expected_distance = 2},
        {.name = "negative_rate", .basis_x = -0.5, .along = 4, .expected_distance = -2}};
    for (travel_row const& row : travel_rows)
    {
        add_test("skeleton.solve_stages.arrivals.travel." + row.name, [row] { check_travel(row); });
    }
    add_test("skeleton.solve_stages.arrivals.zero_source_plus_negative_zero_travel_is_zero_signed_zero",
             check_zero_source_plus_negative_zero_travel_signed_zero);
    add_test("skeleton.solve_stages.arrivals.secondary_source_offset_and_travel",
             check_secondary_source_offset_and_travel);
    add_test("skeleton.solve_stages.arrivals.weight_is_clockwise_parents", check_weight_is_clockwise_parents);
    add_test("skeleton.solve_stages.arrivals.birth_arrivals", check_birth_arrivals);
    add_test("skeleton.solve_stages.arrivals.node_birth_arrival", check_node_birth_arrival);
    std::vector<moment_row> const moment_rows{{.name = "equal_is_shared",
                                               .first = make_test_arrival(1, 1),
                                               .second = make_test_arrival(1, 1),
                                               .is_expected_shared = true},
                                              {.name = "at_sixty_four_ulps_is_shared",
                                               .first = make_test_arrival(1, 1),
                                               .second = make_test_arrival(1 - 0x1p-46, 1),
                                               .is_expected_shared = true},
                                              {.name = "past_sixty_four_ulps_is_apart",
                                               .first = make_test_arrival(1, 1),
                                               .second = make_test_arrival(1 - 0x1p-46 - 0x1p-53, 1),
                                               .is_expected_shared = false},
                                              {.name = "weighted_equal_times_are_shared",
                                               .first = make_test_arrival(2, 2),
                                               .second = make_test_arrival(1, 1),
                                               .is_expected_shared = true},
                                              {.name = "nan_distance_is_apart_nan",
                                               .first = make_test_arrival(not_a_number, 1),
                                               .second = make_test_arrival(1, 1),
                                               .is_expected_shared = false}};
    for (moment_row const& row : moment_rows)
    {
        add_test("skeleton.solve_stages.arrivals.share_moment." + row.name, [row] { check_share_moment(row); });
    }
}

arrival make_test_arrival(double distance, double weight)
{
    return arrival{.distance = skeleton_solver::detail::arrival_distance{distance},
                   .weight = skeleton_solver::detail::edge_weight{weight}};
}

// The square's walls 0 and 3 as parents, from a node added at `position`, so a secondary bisector.
edge_id add_secondary_bisector(solver_state& state, vector2 position)
{
    node_id const source = add_hand_node(state.graph, position);
    return add_hand_bisector(state, hand_bisector{.source = source,
                                                  .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                  .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                  .basis = point(0.5, 0.5)});
}

void expect_bits(double actual, double expected, std::string_view what)
{
    EXPECT_TRUE(have_same_bits(what, "expected", actual, expected));
}

void expect_same_arrival(arrival actual, arrival expected)
{
    expect_bits(actual.distance.value, expected.distance.value, "distance");
    expect_bits(actual.weight.value, expected.weight.value, "weight");
}

arrival unwrap_arrival(std::optional<arrival> const& found)
{
    if (!found.has_value())
    {
        ADD_FAILURE() << "no arrival where one was expected";
        return make_test_arrival(not_a_number, not_a_number);
    }
    return *found;
}

void check_compare(compare_row const& row)
{
    EXPECT_EQ(skeleton_solver::detail::compare_arrivals(row.first, row.second, simultaneity_window_length{row.window}),
              row.expected);
}

// Events 19: (1, 1) against (3, 2) gives d1 * w2 - d2 * w1 = -1, so earlier, as times 1 and 1.5 are.
void check_worked_comparison()
{
    arrival const first = make_test_arrival(1, 1);
    arrival const second = make_test_arrival(3, 2);
    simultaneity_window_length const window{0.0};
    EXPECT_EQ(skeleton_solver::detail::compare_arrivals(first, second, window), arrival_order::earlier);
    EXPECT_EQ(skeleton_solver::detail::compare_arrivals(second, first, window), arrival_order::later);
    expect_bits(skeleton_solver::detail::get_time(first), 1.0, "time of first");
    expect_bits(skeleton_solver::detail::get_time(second), 1.5, "time of second");
}

// Four arrivals, three of them at time 1 and one at time 2: a stable sort at window zero keeps the three in their
// order.
void check_sort_keeps_exact_ties()
{
    std::vector<arrival> arrivals{make_test_arrival(3, 3), make_test_arrival(2, 1), make_test_arrival(2, 2),
                                  make_test_arrival(1, 1)};
    skeleton_solver::detail::sort_stably(std::span<arrival>{arrivals}, [](arrival const& first, arrival const& second) {
        return skeleton_solver::detail::compare_arrivals(first, second, simultaneity_window_length{0.0})
               == arrival_order::earlier;
    });
    std::vector<arrival> const expected{make_test_arrival(3, 3), make_test_arrival(2, 2), make_test_arrival(1, 1),
                                        make_test_arrival(2, 1)};
    ASSERT_EQ(arrivals.size(), expected.size());
    for (std::size_t index = 0; index < arrivals.size(); ++index)
    {
        expect_same_arrival(arrivals[index], expected[index]);
    }
}

void check_later(later_row const& row)
{
    expect_same_arrival(skeleton_solver::detail::get_later_arrival(row.first, row.second),
                        row.is_expected_first ? row.first : row.second);
}

// A primary bisector's source offset is +0; a secondary one's is the cross of the unit separation with the wall's
// basis, times the separation, so a separation (3, 4) of length 5 gives 3 and its mirror -3.
void check_source_offsets()
{
    solver_state state = make_square_state_with_bisectors(1);
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, edge_id{4}), 0.0, "primary");
    edge_id const ahead = add_secondary_bisector(state, point(3, 4));
    edge_id const behind = add_secondary_bisector(state, point(-3, -4));
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, ahead), 3.0, "secondary ahead");
    expect_bits(skeleton_solver::detail::get_source_offset(state.graph, behind), -3.0, "secondary behind");
}

// Events 83: the separation's basis first, the wall's second.
void check_worked_cross()
{
    constexpr double inward = 0.7071067811865476;
    vector2 const bisector = point(inward, inward);
    vector2 const wall = point(0, 1);
    expect_bits(skeleton_solver::detail::project_to_perpendicular(skeleton_solver::detail::separation_basis{bisector},
                                                                  skeleton_solver::detail::wall_basis{wall},
                                                                  skeleton_solver::detail::vector_length{1.0}),
                inward, "bisector against wall");
    expect_bits(skeleton_solver::detail::project_to_perpendicular(skeleton_solver::detail::separation_basis{wall},
                                                                  skeleton_solver::detail::wall_basis{bisector},
                                                                  skeleton_solver::detail::vector_length{1.0}),
                -inward, "wall against bisector");
}

void check_travel(travel_row const& row)
{
    solver_state state = make_square_state_with_bisectors(0);
    edge_id const bisector =
        add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(row.basis_x, 1)});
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
    edge_id const bisector = add_secondary_bisector(state, point(3, 4));
    arrival const made = skeleton_solver::detail::make_arrival(state.graph, bisector, ray_distance{4.0});
    expect_bits(made.distance.value, 5.0, "distance");
}

// Wall 3 of the weighted quadrilateral has the weight 0.2, and the others 1.
void check_weight_is_clockwise_parents()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_weighted_boundary());
    edge_id const bisector =
        add_hand_bisector(state, hand_bisector{.source = node_id{3},
                                               .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{2}},
                                               .basis = point(0.5, 0.5)});
    arrival const made = skeleton_solver::detail::make_arrival(state.graph, bisector, ray_distance{4.0});
    expect_bits(made.weight.value, 0.2, "weight");
    EXPECT_NEAR(made.distance.value, 2.8, 1e-12);
}

void check_birth_arrivals()
{
    solver_state state = make_square_state_with_bisectors(1);
    expect_same_arrival(skeleton_solver::detail::make_birth_arrival(state.graph, edge_id{4}),
                        make_test_arrival(0.0, 1));
    edge_id const secondary = add_secondary_bisector(state, point(3, 4));
    expect_same_arrival(skeleton_solver::detail::make_birth_arrival(state.graph, secondary), make_test_arrival(3, 1));
    solver_state weighted = skeleton_solver::detail::make_solver_state(make_weighted_boundary());
    edge_id const heavy =
        add_hand_bisector(weighted, hand_bisector{.source = node_id{3},
                                                  .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                                  .widdershins_parent = widdershins_parent_id{edge_id{2}},
                                                  .basis = point(0.5, 0.5)});
    expect_same_arrival(skeleton_solver::detail::make_birth_arrival(weighted.graph, heavy),
                        make_test_arrival(0.0, 0.2));
}

// An exterior node is at distance 0 and weight 1; an interior node takes its first outgoing interior edge, after the
// exterior ones; one with none has no birth arrival.
void check_node_birth_arrival()
{
    solver_state state = make_square_state_with_bisectors(1);
    std::optional<arrival> const exterior = skeleton_solver::detail::find_node_birth_arrival(state.graph, node_id{2});
    expect_same_arrival(unwrap_arrival(exterior), make_test_arrival(0.0, 1.0));
    edge_id const secondary = add_secondary_bisector(state, point(3, 4));
    node_id const dated = add_hand_node(state.graph, point(1, 1));
    state.graph.nodes[static_cast<std::size_t>(dated.value)].out_edges.value = {edge_id{1}, secondary, edge_id{4}};
    std::optional<arrival> const born = skeleton_solver::detail::find_node_birth_arrival(state.graph, dated);
    expect_same_arrival(unwrap_arrival(born), make_test_arrival(3, 1));
    state.graph.nodes[static_cast<std::size_t>(dated.value)].out_edges.value = {edge_id{1}};
    EXPECT_FALSE(skeleton_solver::detail::find_node_birth_arrival(state.graph, dated).has_value());
    state.graph.nodes[static_cast<std::size_t>(dated.value)].out_edges.value = {};
    EXPECT_FALSE(skeleton_solver::detail::find_node_birth_arrival(state.graph, dated).has_value());
}

void check_share_moment(moment_row const& row)
{
    EXPECT_EQ(skeleton_solver::detail::do_arrivals_share_moment(row.first, row.second), row.is_expected_shared);
    EXPECT_EQ(skeleton_solver::detail::do_arrivals_share_moment(row.second, row.first), row.is_expected_shared);
}
}
