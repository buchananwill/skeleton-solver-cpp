#include "arrival.h"
#include "collision.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_link_states.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::collide_interior_edges;
using skeleton_solver::detail::colliding_edges;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::price_head_on_pair;
using skeleton_solver::detail::solver_state;

struct head_on_row
{
    std::string name;
    wall_weights weights;
    expected_event expected;
};

[[nodiscard]] solver_state make_weighted_head_on_state(wall_weights weights);
[[nodiscard]] expected_event make_head_on_event(arrival at, vector2 position, colliding_edges edges,
                                                collision_type type);
void check_head_on(head_on_row const& row);
void check_priced_head_on_is_adjacent_by_link();
void check_priced_head_on_meets_at_the_midpoint_when_the_rates_cancel();
void check_a_combined_rate_above_the_bound_prices_an_event();

// Events 24: the meeting splits the separation where the two times agree. The target's source offset is -2 in the
// first row and the instigator's in the second.
void add_pricing_head_on_rows()
{
    std::vector<head_on_row> const rows{
        {.name = "numerator_with_a_target_offset",
         .weights = {.wall_zero{3}, .wall_two{1}},
         .expected =
             make_head_on_event(make_arrival(1.5, 3), point(1.5, 2), make_edge_pair(hand_instigator{4}, hand_target{5}),
                                collision_type::interior_non_adjacent)},
        {.name = "numerator_with_an_instigator_offset",
         .weights = {.wall_zero{1}, .wall_two{3}},
         .expected =
             make_head_on_event(make_arrival(1.5, 3), point(0.5, 2), make_edge_pair(hand_instigator{5}, hand_target{4}),
                                collision_type::interior_non_adjacent)},
        {.name = "unit_weights",
         .weights = {.wall_zero{1}, .wall_two{1}},
         .expected =
             make_head_on_event(make_arrival(1, 1), point(1, 2), make_edge_pair(hand_instigator{4}, hand_target{5}),
                                collision_type::interior_non_adjacent)}};
    for (head_on_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.head_on." + row.name, [row] { check_head_on(row); });
    }
    add_test("skeleton.solve_stages.pricing.head_on.priced_pair_is_adjacent_by_link",
             check_priced_head_on_is_adjacent_by_link);
    add_test("skeleton.solve_stages.pricing.head_on.priced_pair_meets_at_the_midpoint_when_the_rates_cancel",
             check_priced_head_on_meets_at_the_midpoint_when_the_rates_cancel);
    add_test("skeleton.solve_stages.pricing.head_on.a_combined_rate_above_the_rounding_bound_prices_an_event",
             check_a_combined_rate_above_the_bound_prices_an_event);
}

solver_state make_weighted_head_on_state(wall_weights weights)
{
    solver_state state = make_head_on_state();
    set_wall_weights(state, weights);
    return state;
}

expected_event make_head_on_event(arrival at, vector2 position, colliding_edges edges, collision_type type)
{
    return expected_event{.at = at,
                          .position = position,
                          .edges = edges,
                          .kind = intersection_kind::head_on,
                          .type = type,
                          .struck = std::nullopt};
}

// The pair's own event is the only one, as neither bisector is a reflex primary one.
void check_head_on(head_on_row const& row)
{
    solver_state const state = make_weighted_head_on_state(row.weights);
    expect_events(collide_interior_edges(state, row.expected.edges), {row.expected});
}

// The priced meeting is the same as the normal lane's, the pair taking its type from its links alone.
void check_priced_head_on_is_adjacent_by_link()
{
    solver_state state = make_weighted_head_on_state({.wall_zero{3}, .wall_two{1}});
    colliding_edges const pair = make_edge_pair(hand_instigator{4}, hand_target{5});
    expect_event(price_head_on_pair(state, pair),
                 make_head_on_event(make_arrival(1.5, 3), point(1.5, 2), pair, collision_type::interior_non_adjacent));
    set_clockwise_edge(state, edge_id{4}, edge_id{5});
    expect_event(price_head_on_pair(state, pair),
                 make_head_on_event(make_arrival(1.5, 3), point(1.5, 2), pair, collision_type::interior_pair));
}

// Rates 1 and -1 leave no time at which the two agree; the separation 2 is halved, and the arrivals 1 and -1 differ
// without the event being phantom.
void check_priced_head_on_meets_at_the_midpoint_when_the_rates_cancel()
{
    solver_state const state = make_cancelling_state();
    expect_event(price_head_on_pair(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 make_head_on_event(make_arrival(1, 1), point(1, 2), make_edge_pair(hand_instigator{4}, hand_target{5}),
                                    collision_type::interior_non_adjacent));
}

// One step of wall 2's weight above the bound row of the kind rows, a combined rate of 2^-50 + 2^-52 against a bound
// of about 2^-50: the meeting is priced.
void check_a_combined_rate_above_the_bound_prices_an_event()
{
    solver_state const state = make_bound_state(wall_two_weight{1 + 0x1p-51 + 0x1p-52});
    EXPECT_EQ(unwrap_events(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5}))).size(),
              1U);
}
}
