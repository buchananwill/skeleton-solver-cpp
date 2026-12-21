#include "arrival.h"
#include "collision.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::collide_interior_edges;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wavefront_segment;

enum class link_side { instigator_clockwise, target_clockwise, instigator_widdershins };

struct adjacency_row
{
    std::string name;
    link_side linked;
    collision_type type;
};

using wall_zero_weight = skeleton_solver::strong_value<struct wall_zero_weight_tag, double>;
using wall_one_weight = skeleton_solver::strong_value<struct wall_one_weight_tag, double>;

struct weight_row
{
    std::string name;
    wall_zero_weight wall_zero;
    wall_one_weight wall_one;
};

[[nodiscard]] expected_event make_crossing_event(arrival at, collision_type type);
void write_link(solver_state& state, link_side linked);
void add_adjacency_rows();
void add_phantom_rows();
void add_split_rows();
void check_adjacency(adjacency_row const& row);
void check_unlinked_pair_is_non_adjacent();
void check_weighted_phantom(weight_row const& row);
void check_negative_distance_is_phantom();
void check_zero_distance_is_phantom();
void check_collinear_from_the_first_prices_an_event();
void check_primary_reflex_instigator_splits_first();
void check_broken_segment_fails_the_pair();

void add_pair_event_rows()
{
    add_adjacency_rows();
    add_phantom_rows();
    add_split_rows();
}

// Events 25: a pair's event is adjacent where either one's stored clockwise link names the other, and by no other link.
void add_adjacency_rows()
{
    add_test("skeleton.solve_stages.pricing.pair.unlinked_is_non_adjacent", check_unlinked_pair_is_non_adjacent);
    std::vector<adjacency_row> const rows{{.name = "linked_from_the_instigator",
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
// carries the later of the two arrivals either way.
void add_phantom_rows()
{
    std::vector<weight_row> const rows{{.name = "the_instigator_is_the_later_arrival", .wall_zero{1}, .wall_one{2}},
                                       {.name = "the_target_is_the_later_arrival", .wall_zero{2}, .wall_one{1}}};
    for (weight_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.phantom." + row.name, [row] { check_weighted_phantom(row); });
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

// Both rays meet at (1, 1), two along each of their bases, so each arrives at distance 1.
expected_event make_crossing_event(arrival at, collision_type type)
{
    return expected_event{.at = at,
                          .position = point(1, 1),
                          .edges = make_edge_pair(4, 5),
                          .kind = intersection_kind::converging,
                          .type = type,
                          .struck = std::nullopt};
}

void write_link(solver_state& state, link_side linked)
{
    switch (linked)
    {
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

void check_unlinked_pair_is_non_adjacent()
{
    solver_state const state = make_corner_pair_state(point(0.5, 0.5), point(0.5, -0.5));
    expect_events(collide_interior_edges(state, make_edge_pair(4, 5)),
                  {make_crossing_event(make_arrival(1, 1), collision_type::interior_non_adjacent)});
}

void check_adjacency(adjacency_row const& row)
{
    solver_state state = make_corner_pair_state(point(0.5, 0.5), point(0.5, -0.5));
    write_link(state, row.linked);
    expect_events(collide_interior_edges(state, make_edge_pair(4, 5)),
                  {make_crossing_event(make_arrival(1, 1), row.type)});
}

// The distances are both 1 and the times 1 and 0.5, or 0.5 and 1; the event carries the later time's arrival, whose
// distance and weight read (1, 1) in each row against (1, 2) for the other.
void check_weighted_phantom(weight_row const& row)
{
    solver_state state = make_corner_pair_state(point(0.5, 0.5), point(0.5, -0.5));
    state.graph.exterior_weights[0] = row.wall_zero.value;
    state.graph.exterior_weights[1] = row.wall_one.value;
    expect_events(collide_interior_edges(state, make_edge_pair(4, 5)),
                  {make_crossing_event(make_arrival(1, 1), collision_type::phantom_divergent_offset)});
}

// Both arrive at -1, the same moment, but the instigator's distance is not above zero.
void check_negative_distance_is_phantom()
{
    solver_state const state = make_negative_pair_state();
    expect_events(collide_interior_edges(state, make_edge_pair(4, 5)),
                  {expected_event{.at = make_arrival(-1, 1),
                                  .position = point(-1, 1),
                                  .edges = make_edge_pair(4, 5),
                                  .kind = intersection_kind::converging,
                                  .type = collision_type::phantom_divergent_offset,
                                  .struck = std::nullopt}});
}

// Both rates are zero, so both arrive at exactly 0: the same moment, and a distance that is at most zero. The meeting
// is at (0, 2) up to the rounding of a separation that is not axis-aligned.
void check_zero_distance_is_phantom()
{
    solver_state const state = make_zero_rate_state();
    std::vector<collision_event> const events = unwrap_events(collide_interior_edges(state, make_edge_pair(4, 5)));
    ASSERT_EQ(events.size(), 1U);
    expect_same_arrival(events.front().arrival, make_arrival(0, 1));
    EXPECT_EQ(events.front().type, collision_type::phantom_divergent_offset);
    EXPECT_EQ(events.front().intersection, intersection_kind::converging);
    EXPECT_NEAR(events.front().position.x, 0, 1e-12);
    EXPECT_NEAR(events.front().position.y, 2, 1e-12);
}

// The first source lies behind the second on one line: the travels are the separation, sqrt(8), and 0.
void check_collinear_from_the_first_prices_an_event()
{
    solver_state const state = make_collinear_state();
    expect_events(collide_interior_edges(state, make_edge_pair(4, 5)),
                  {expected_event{.at = make_arrival(1.4142135623730951, 1),
                                  .position = point(1.4142135623730951, 1.4142135623730951),
                                  .edges = make_edge_pair(4, 5),
                                  .kind = intersection_kind::co_linear_from_1,
                                  .type = collision_type::phantom_divergent_offset,
                                  .struck = std::nullopt}});
}

// Bisector 4 strikes wall 2 at (4, 4) at offset 4 and wall 1 at (1, 1) at offset 1; its pair with 6 comes after.
void check_primary_reflex_instigator_splits_first()
{
    solver_state const state = make_double_strike_state();
    std::vector<collision_event> const events = unwrap_events(collide_interior_edges(state, make_edge_pair(4, 6)));
    ASSERT_EQ(events.size(), 3U);
    expect_event(events[0], expected_event{.at = make_arrival(4, 1),
                                           .position = point(4, 4),
                                           .edges = make_edge_pair(4, 2),
                                           .kind = intersection_kind::diverging,
                                           .type = collision_type::interior_against_exterior,
                                           .struck = wavefront_segment{.wall = exterior_id{2},
                                                                       .from = segment_from_id{edge_id{6}},
                                                                       .to = segment_to_id{edge_id{7}}}});
    expect_event(events[1], expected_event{.at = make_arrival(1, 1),
                                           .position = point(1, 1),
                                           .edges = make_edge_pair(4, 1),
                                           .kind = intersection_kind::converging,
                                           .type = collision_type::interior_against_exterior,
                                           .struck = wavefront_segment{.wall = exterior_id{1},
                                                                       .from = segment_from_id{edge_id{5}},
                                                                       .to = segment_to_id{edge_id{6}}}});
    EXPECT_EQ(events[2].edges.instigator.value.value, 4);
    EXPECT_EQ(events[2].edges.target.value.value, 6);
    EXPECT_EQ(events[2].intersection, intersection_kind::converging);
    EXPECT_EQ(events[2].type, collision_type::phantom_divergent_offset);
}

// A split that fails fails the pair: no event is priced beside it.
void check_broken_segment_fails_the_pair()
{
    solver_state const state = make_broken_double_strike_state();
    expect_failure(collide_interior_edges(state, make_edge_pair(4, 6)), step_failure_kind::broken_wavefront_link);
}
}
