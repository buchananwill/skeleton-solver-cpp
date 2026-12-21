#include "collision.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::offset_time;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::find_or_compute_collision;
using skeleton_solver::detail::solver_state;

using both_walls_weight = skeleton_solver::strong_value<struct both_walls_weight_tag, double>;

struct bound_row
{
    std::string name;
    both_walls_weight weight;
    std::optional<offset_time> max_offset;
    collision_type type;
};

void check_bound(bound_row const& row);
void check_split_beyond_the_bound_keeps_its_segment();
void check_wall_target_prices_the_direct_strike();
void check_wall_target_beyond_the_bound_keeps_its_segment();

// Events 28: an event past the instigator's bound is `out_of_bounds` with every other field kept. The bound is a time,
// compared with the event's arrival at window zero, and a bound of 0 or NaN, being falsy, clamps nothing.
void add_pricing_bound_rows()
{
    std::vector<bound_row> const rows{
        {.name = "beyond_the_bound", .weight{1}, .max_offset = offset_time{0.5}, .type = collision_type::out_of_bounds},
        {.name = "at_the_bound",
         .weight{1},
         .max_offset = offset_time{1},
         .type = collision_type::interior_non_adjacent},
        {.name = "within_the_bound",
         .weight{1},
         .max_offset = offset_time{2},
         .type = collision_type::interior_non_adjacent},
        {.name = "no_bound", .weight{1}, .max_offset = std::nullopt, .type = collision_type::interior_non_adjacent},
        {.name = "a_zero_bound_clamps_nothing",
         .weight{1},
         .max_offset = offset_time{0},
         .type = collision_type::interior_non_adjacent},
        {.name = "a_not_a_number_bound_clamps_nothing",
         .weight{1},
         .max_offset = offset_time{not_a_number},
         .type = collision_type::interior_non_adjacent},
        {.name = "a_negative_bound_clamps",
         .weight{1},
         .max_offset = offset_time{-1},
         .type = collision_type::out_of_bounds},
        {.name = "weighted_bound_above_the_time_is_within",
         .weight{2},
         .max_offset = offset_time{0.75},
         .type = collision_type::interior_non_adjacent},
        {.name = "weighted_bound_below_the_time_is_beyond",
         .weight{2},
         .max_offset = offset_time{0.25},
         .type = collision_type::out_of_bounds}};
    for (bound_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.bound." + row.name, [row] { check_bound(row); });
    }
    add_test("skeleton.solve_stages.pricing.bound.a_split_beyond_the_bound_keeps_its_segment",
             check_split_beyond_the_bound_keeps_its_segment);
    add_test("skeleton.solve_stages.pricing.wall_target.prices_the_direct_strike",
             check_wall_target_prices_the_direct_strike);
    add_test("skeleton.solve_stages.pricing.wall_target.beyond_the_bound_keeps_its_segment",
             check_wall_target_beyond_the_bound_keeps_its_segment);
}

// Equal weights on both walls leave the two times equal, so the pair's one event is not phantom; its arrival is the
// distance 1 at that weight.
void check_bound(bound_row const& row)
{
    solver_state state = make_crossing_state();
    set_wall_weights(state, {.wall_zero{row.weight.value}, .wall_one{row.weight.value}});
    skeleton_solver::detail::get_interior_edge(state.graph, edge_id{4}).max_offset = row.max_offset;
    expect_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                  {make_crossing_event(make_arrival(1, row.weight.value), row.type)});
}

// The bound 2 sits between the splits' offsets 1 and 4, and under the pair's arrival, 5.
void check_split_beyond_the_bound_keeps_its_segment()
{
    solver_state state = make_double_strike_state();
    skeleton_solver::detail::get_interior_edge(state.graph, edge_id{4}).max_offset = offset_time{2};
    std::vector<collision_event> const events =
        unwrap_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{6})));
    ASSERT_EQ(events.size(), 3U);
    expect_event(events[0], make_wall_two_strike(collision_type::out_of_bounds));
    expect_event(events[1], make_wall_one_strike(collision_type::interior_against_exterior));
    EXPECT_EQ(events[2].type, collision_type::out_of_bounds);
}

// A reflex instigator against a wall prices the direct strike, whose arrival is 1 at (1, 1) on the wall 1's segment.
void check_wall_target_prices_the_direct_strike()
{
    solver_state state = make_double_strike_state();
    expect_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{1})),
                  {make_wall_one_strike(collision_type::interior_against_exterior)});
}

void check_wall_target_beyond_the_bound_keeps_its_segment()
{
    solver_state state = make_double_strike_state();
    skeleton_solver::detail::get_interior_edge(state.graph, edge_id{4}).max_offset = offset_time{0.5};
    expect_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{1})),
                  {make_wall_one_strike(collision_type::out_of_bounds)});
}
}
