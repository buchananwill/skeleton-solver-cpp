#include "arrival.h"
#include "collision.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_member.h"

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
using skeleton_solver::exterior_id;
using skeleton_solver::offset_time;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::find_or_compute_collision;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_segment;

using both_walls_weight = skeleton_solver::strong_value<struct both_walls_weight_tag, double>;

struct bound_row
{
    std::string name;
    both_walls_weight weight;
    std::optional<offset_time> max_offset;
    arrival at;
    collision_type type;
};

void check_bound(bound_row const& row);
void check_split_beyond_the_bound_keeps_its_segment();
void check_wall_target_prices_the_direct_strike();
void check_wall_target_beyond_the_bound_keeps_its_segment();

[[nodiscard]] wavefront_segment make_first_wall_segment();

// Events 28: an event past the instigator's bound is `out_of_bounds` with every other field kept. The bound is a time,
// compared with the event's arrival at window zero, and a bound of 0 or NaN, being falsy, clamps nothing.
void add_bound_rows()
{
    std::vector<bound_row> const rows{{.name = "beyond_the_bound",
                                       .weight{1},
                                       .max_offset = offset_time{0.5},
                                       .at = make_arrival(1, 1),
                                       .type = collision_type::out_of_bounds},
                                      {.name = "at_the_bound",
                                       .weight{1},
                                       .max_offset = offset_time{1},
                                       .at = make_arrival(1, 1),
                                       .type = collision_type::interior_non_adjacent},
                                      {.name = "within_the_bound",
                                       .weight{1},
                                       .max_offset = offset_time{2},
                                       .at = make_arrival(1, 1),
                                       .type = collision_type::interior_non_adjacent},
                                      {.name = "no_bound",
                                       .weight{1},
                                       .max_offset = std::nullopt,
                                       .at = make_arrival(1, 1),
                                       .type = collision_type::interior_non_adjacent},
                                      {.name = "a_zero_bound_clamps_nothing",
                                       .weight{1},
                                       .max_offset = offset_time{0},
                                       .at = make_arrival(1, 1),
                                       .type = collision_type::interior_non_adjacent},
                                      {.name = "a_not_a_number_bound_clamps_nothing",
                                       .weight{1},
                                       .max_offset = offset_time{not_a_number},
                                       .at = make_arrival(1, 1),
                                       .type = collision_type::interior_non_adjacent},
                                      {.name = "a_negative_bound_clamps",
                                       .weight{1},
                                       .max_offset = offset_time{-1},
                                       .at = make_arrival(1, 1),
                                       .type = collision_type::out_of_bounds},
                                      {.name = "weighted_bound_above_the_time_is_within",
                                       .weight{2},
                                       .max_offset = offset_time{0.75},
                                       .at = make_arrival(1, 2),
                                       .type = collision_type::interior_non_adjacent},
                                      {.name = "weighted_bound_below_the_time_is_beyond",
                                       .weight{2},
                                       .max_offset = offset_time{0.25},
                                       .at = make_arrival(1, 2),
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

// Both walls at weight 2 leave the two times equal, so the pair's one event is not phantom.
void check_bound(bound_row const& row)
{
    solver_state state = make_corner_pair_state(point(0.5, 0.5), point(0.5, -0.5));
    state.graph.exterior_weights[0] = row.weight.value;
    state.graph.exterior_weights[1] = row.weight.value;
    skeleton_solver::detail::get_interior_edge(state.graph, edge_id{4}).max_offset = row.max_offset;
    expect_events(find_or_compute_collision(state, make_edge_pair(4, 5)),
                  {expected_event{.at = row.at,
                                  .position = point(1, 1),
                                  .edges = make_edge_pair(4, 5),
                                  .kind = intersection_kind::converging,
                                  .type = row.type,
                                  .struck = std::nullopt}});
}

wavefront_segment make_first_wall_segment()
{
    return wavefront_segment{
        .wall = exterior_id{1}, .from = segment_from_id{edge_id{5}}, .to = segment_to_id{edge_id{6}}};
}

// The bound 2 sits between the splits' offsets 1 and 4, and under the pair's arrival, 5.
void check_split_beyond_the_bound_keeps_its_segment()
{
    solver_state state = make_double_strike_state();
    skeleton_solver::detail::get_interior_edge(state.graph, edge_id{4}).max_offset = offset_time{2};
    priced_events const priced = find_or_compute_collision(state, make_edge_pair(4, 6));
    std::vector<skeleton_solver::detail::collision_event> const events = unwrap_events(priced);
    ASSERT_EQ(events.size(), 3U);
    expect_event(events[0], expected_event{.at = make_arrival(4, 1),
                                           .position = point(4, 4),
                                           .edges = make_edge_pair(4, 2),
                                           .kind = intersection_kind::diverging,
                                           .type = collision_type::out_of_bounds,
                                           .struck = wavefront_segment{.wall = exterior_id{2},
                                                                       .from = segment_from_id{edge_id{6}},
                                                                       .to = segment_to_id{edge_id{7}}}});
    expect_event(events[1], expected_event{.at = make_arrival(1, 1),
                                           .position = point(1, 1),
                                           .edges = make_edge_pair(4, 1),
                                           .kind = intersection_kind::converging,
                                           .type = collision_type::interior_against_exterior,
                                           .struck = make_first_wall_segment()});
    EXPECT_EQ(events[2].type, collision_type::out_of_bounds);
}

// A reflex instigator against a wall prices the direct strike, whose arrival is 1 at (1, 1) on the wall 1's segment.
void check_wall_target_prices_the_direct_strike()
{
    solver_state state = make_double_strike_state();
    expect_events(find_or_compute_collision(state, make_edge_pair(4, 1)),
                  {expected_event{.at = make_arrival(1, 1),
                                  .position = point(1, 1),
                                  .edges = make_edge_pair(4, 1),
                                  .kind = intersection_kind::converging,
                                  .type = collision_type::interior_against_exterior,
                                  .struck = make_first_wall_segment()}});
}

void check_wall_target_beyond_the_bound_keeps_its_segment()
{
    solver_state state = make_double_strike_state();
    skeleton_solver::detail::get_interior_edge(state.graph, edge_id{4}).max_offset = offset_time{0.5};
    expect_events(find_or_compute_collision(state, make_edge_pair(4, 1)),
                  {expected_event{.at = make_arrival(1, 1),
                                  .position = point(1, 1),
                                  .edges = make_edge_pair(4, 1),
                                  .kind = intersection_kind::converging,
                                  .type = collision_type::out_of_bounds,
                                  .struck = make_first_wall_segment()}});
}
}
