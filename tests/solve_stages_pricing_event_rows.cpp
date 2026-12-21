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
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::collide_interior_edges;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

enum class link_side { none, instigator_clockwise, target_clockwise, instigator_widdershins };

struct adjacency_row
{
    std::string name;
    link_side linked;
    collision_type type;
};

struct weight_row
{
    std::string name;
    wall_weights weights;
};

void write_link(solver_state& state, link_side linked);
void add_adjacency_rows();
void add_phantom_rows();
void add_split_rows();
void check_adjacency(adjacency_row const& row);
void check_weighted_phantom(weight_row const& row);
void check_non_finite_weight_is_phantom(weight_row const& row);
void check_negative_distance_is_phantom();
void check_zero_distance_is_phantom();
void check_collinear_from_the_first_prices_an_event();
void check_primary_reflex_instigator_splits_first();
void check_broken_segment_fails_the_pair();

void add_pricing_event_rows()
{
    add_adjacency_rows();
    add_phantom_rows();
    add_split_rows();
}

// Events 25: a pair's event is adjacent where either one's stored clockwise link names the other, and by no other link.
void add_adjacency_rows()
{
    std::vector<adjacency_row> const rows{
        {.name = "unlinked_is_non_adjacent", .linked = link_side::none, .type = collision_type::interior_non_adjacent},
        {.name = "linked_from_the_instigator",
         .linked = link_side::instigator_clockwise,
         .type = collision_type::interior_pair},
        {.name = "linked_from_the_target",
         .linked = link_side::target_clockwise,
         .type = collision_type::interior_pair},
        {.name = "a_widdershins_link_alone_is_not_adjacency",
         .linked = link_side::instigator_widdershins,
         .type = collision_type::interior_non_adjacent}};
    for (adjacency_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.pair." + row.name, [row] { check_adjacency(row); });
    }
}

// Events 25 and 26: the event is phantom where the two times differ or the first's distance is at most zero, and
// carries the later of the two arrivals either way. A time that is not a number differs from every other.
void add_phantom_rows()
{
    std::vector<weight_row> const rows{
        {.name = "the_instigator_is_the_later_arrival", .weights = {.wall_zero{1}, .wall_one{2}}},
        {.name = "the_target_is_the_later_arrival", .weights = {.wall_zero{2}, .wall_one{1}}}};
    for (weight_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.phantom." + row.name, [row] { check_weighted_phantom(row); });
    }
    std::vector<weight_row> const non_finite_rows{
        {.name = "a_not_a_number_weight_is_phantom", .weights = {.wall_zero{not_a_number}}},
        {.name = "an_infinite_weight_is_phantom", .weights = {.wall_zero{positive_infinity}}}};
    for (weight_row const& row : non_finite_rows)
    {
        add_test("skeleton.solve_stages.pricing.phantom." + row.name,
                 [row] { check_non_finite_weight_is_phantom(row); });
    }
    add_test("skeleton.solve_stages.pricing.phantom.a_negative_distance_is_phantom",
             check_negative_distance_is_phantom);
    add_test("skeleton.solve_stages.pricing.phantom.a_zero_distance_is_phantom", check_zero_distance_is_phantom);
    add_test("skeleton.solve_stages.pricing.pair.collinear_from_the_first_prices_an_event",
             check_collinear_from_the_first_prices_an_event);
}

// Events 27: on a pair of a primary reflex instigator the two splits come first, widdershins first.
void add_split_rows()
{
    add_test("skeleton.solve_stages.pricing.splits.primary_reflex_instigator_splits_first",
             check_primary_reflex_instigator_splits_first);
    add_test("skeleton.solve_stages.pricing.splits.a_broken_segment_fails_the_pair",
             check_broken_segment_fails_the_pair);
}

void write_link(solver_state& state, link_side linked)
{
    switch (linked)
    {
    case link_side::none:
        return;
    case link_side::instigator_clockwise:
        set_clockwise_edge(state, edge_id{4}, edge_id{5});
        return;
    case link_side::target_clockwise:
        set_clockwise_edge(state, edge_id{5}, edge_id{4});
        return;
    case link_side::instigator_widdershins:
        set_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{5});
        return;
    }
}

void check_adjacency(adjacency_row const& row)
{
    solver_state state = make_crossing_state();
    write_link(state, row.linked);
    expect_events(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                  {make_crossing_event(make_arrival(1, 1), row.type)});
}

// The distances are both 1 and the times 1 and 0.5, or 0.5 and 1; the event carries the later time's arrival, whose
// distance and weight read (1, 1) in each row against (1, 2) for the other.
void check_weighted_phantom(weight_row const& row)
{
    solver_state state = make_crossing_state();
    set_wall_weights(state, row.weights);
    expect_events(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                  {make_crossing_event(make_arrival(1, 1), collision_type::phantom_divergent_offset)});
}

// A weight that is not a number or is infinite leaves the two times unequal, whatever else holds.
void check_non_finite_weight_is_phantom(weight_row const& row)
{
    solver_state state = make_crossing_state();
    set_wall_weights(state, row.weights);
    expect_types(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 {collision_type::phantom_divergent_offset});
}

// Both arrive at -1, the same moment, but the instigator's distance is not above zero.
void check_negative_distance_is_phantom()
{
    solver_state const state = make_negative_pair_state();
    expect_events(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                  {expected_event{.at = make_arrival(-1, 1),
                                  .position = point(-1, 1),
                                  .edges = make_edge_pair(hand_instigator{4}, hand_target{5}),
                                  .kind = intersection_kind::converging,
                                  .type = collision_type::phantom_divergent_offset,
                                  .struck = std::nullopt}});
}

// Both rates are zero, so both arrive at exactly 0: the same moment, and a distance that is at most zero. The rays
// meet 4 along each basis: the separation sqrt(8) times its unit component 0.7071067811865475 is exactly 2, so the
// travels are exactly 4 and the position exactly (0, 2).
void check_zero_distance_is_phantom()
{
    solver_state const state = make_zero_rate_state();
    expect_events(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                  {expected_event{.at = make_arrival(0, 1),
                                  .position = point(0, 2),
                                  .edges = make_edge_pair(hand_instigator{4}, hand_target{5}),
                                  .kind = intersection_kind::converging,
                                  .type = collision_type::phantom_divergent_offset,
                                  .struck = std::nullopt}});
}

// The first source lies behind the second on one line: the travels are the separation, sqrt(8), and 0.
void check_collinear_from_the_first_prices_an_event()
{
    solver_state const state = make_collinear_state();
    expect_events(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                  {expected_event{.at = make_arrival(1.4142135623730951, 1),
                                  .position = point(1.4142135623730951, 1.4142135623730951),
                                  .edges = make_edge_pair(hand_instigator{4}, hand_target{5}),
                                  .kind = intersection_kind::co_linear_from_1,
                                  .type = collision_type::phantom_divergent_offset,
                                  .struck = std::nullopt}});
}

// Bisector 4 strikes wall 2 at (4, 4) at offset 4 and wall 1 at (1, 1) at offset 1; its pair with 6 comes after.
void check_primary_reflex_instigator_splits_first()
{
    solver_state const state = make_double_strike_state();
    std::vector<collision_event> const events =
        unwrap_events(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{6})));
    ASSERT_EQ(events.size(), 3U);
    expect_event(events[0], make_wall_two_strike(collision_type::interior_against_exterior));
    expect_event(events[1], make_wall_one_strike(collision_type::interior_against_exterior));
    EXPECT_EQ(events[2].edges.instigator.value.value, 4);
    EXPECT_EQ(events[2].edges.target.value.value, 6);
    EXPECT_EQ(events[2].intersection, intersection_kind::converging);
    EXPECT_EQ(events[2].type, collision_type::phantom_divergent_offset);
}

// A split that fails fails the pair: no event is priced beside it.
void check_broken_segment_fails_the_pair()
{
    solver_state const state = make_broken_double_strike_state();
    expect_failure(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{6})),
                   step_failure_kind::broken_wavefront_link);
}
}
