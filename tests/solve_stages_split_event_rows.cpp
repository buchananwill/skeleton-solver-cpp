#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_split_checks.h"
#include "solve_stages_split_states.h"
#include "solver_state.h"
#include "split_events.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::bisector_basis;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::instigator_id;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::ring_direction;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wall_basis;

// Where the rows state a decimal that the arithmetic reaches through a square root, this is its tolerance.
constexpr double root_rounding = 1e-12;

struct accepted_row
{
    std::string name;
    int accepted_wall;
};

void check_incenter_worked_example();
void check_behind_refuses_via_a_bisector();
void check_behind_refuses_from_a_wall();
void check_rate_spellings_differ_on_an_exact_zero_signed_zero();
void check_divisor_refuses_via_a_bisector();
void check_divisor_refuses_from_a_wall();
void check_direct_strike_takes_the_first_segment();
void check_incenter_takes_the_first_unrefused_segment();
void check_direct_strike_has_no_source_offset();
void check_secondary_has_no_split_via_a_bisector();
void check_secondary_has_no_incenter_after_the_direct_strike();
void check_accepted_parent_fails_without_a_direct_strike();
void check_accepted_parent_is_ignored_by_a_direct_strike();
void check_accepted_blocks_via_a_bisector(accepted_row const& row);
void check_direction_names_the_side_of_the_bisector();
void check_exterior_target_has_no_split();
void check_reversed_ray_only_keeps_the_forward_kind();
void check_unmet_forward_ray_is_refused();
void check_broken_link_fails_via_a_bisector();
void check_broken_link_fails_from_a_wall();

[[nodiscard]] expected_split make_strike_split(skeleton_solver::detail::wavefront_segment struck);
[[nodiscard]] split_result split_via_bisector(solver_state const& state, edge_id instigator, ring_direction direction);
[[nodiscard]] split_result split_from_wall(solver_state const& state, edge_id instigator);

void add_split_event_rows()
{
    add_test("skeleton.solve_stages.splits.incenter.worked_example", check_incenter_worked_example);
    add_test("skeleton.solve_stages.splits.behind.refuses_via_a_bisector", check_behind_refuses_via_a_bisector);
    add_test("skeleton.solve_stages.splits.behind.refuses_from_a_wall", check_behind_refuses_from_a_wall);
    add_test("skeleton.solve_stages.splits.rate_spellings_differ_on_an_exact_zero_signed_zero",
             check_rate_spellings_differ_on_an_exact_zero_signed_zero);
    add_test("skeleton.solve_stages.splits.divisor.refuses_via_a_bisector", check_divisor_refuses_via_a_bisector);
    add_test("skeleton.solve_stages.splits.divisor.refuses_from_a_wall", check_divisor_refuses_from_a_wall);
    add_test("skeleton.solve_stages.splits.segment.direct_strike_takes_the_first",
             check_direct_strike_takes_the_first_segment);
    add_test("skeleton.solve_stages.splits.segment.incenter_takes_the_first_unrefused",
             check_incenter_takes_the_first_unrefused_segment);
    add_test("skeleton.solve_stages.splits.direct_strike.has_no_source_offset",
             check_direct_strike_has_no_source_offset);
    add_test("skeleton.solve_stages.splits.secondary.has_no_split_via_a_bisector",
             check_secondary_has_no_split_via_a_bisector);
    add_test("skeleton.solve_stages.splits.secondary.has_no_incenter_after_the_direct_strike",
             check_secondary_has_no_incenter_after_the_direct_strike);
    add_test("skeleton.solve_stages.splits.accepted.parent_fails_without_a_direct_strike",
             check_accepted_parent_fails_without_a_direct_strike);
    add_test("skeleton.solve_stages.splits.accepted.parent_is_ignored_by_a_direct_strike",
             check_accepted_parent_is_ignored_by_a_direct_strike);
    std::vector<accepted_row> const accepted_rows{{.name = "struck_wall", .accepted_wall = 1},
                                                  {.name = "clockwise_parent", .accepted_wall = 0},
                                                  {.name = "widdershins_parent", .accepted_wall = 3}};
    for (accepted_row const& row : accepted_rows)
    {
        add_test("skeleton.solve_stages.splits.accepted.blocks_via_a_bisector." + row.name,
                 [row] { check_accepted_blocks_via_a_bisector(row); });
    }
    add_test("skeleton.solve_stages.splits.direction.names_the_side_of_the_bisector",
             check_direction_names_the_side_of_the_bisector);
    add_test("skeleton.solve_stages.splits.rank.exterior_target_has_no_split", check_exterior_target_has_no_split);
    add_test("skeleton.solve_stages.splits.kind.only_the_reversed_ray_reaches_keeps_the_forward_kind",
             check_reversed_ray_only_keeps_the_forward_kind);
    add_test("skeleton.solve_stages.splits.non_finite.unmet_forward_ray_is_refused",
             check_unmet_forward_ray_is_refused);
    add_test("skeleton.solve_stages.splits.broken_link.fails_via_a_bisector", check_broken_link_fails_via_a_bisector);
    add_test("skeleton.solve_stages.splits.broken_link.fails_from_a_wall", check_broken_link_fails_from_a_wall);
}

// The strike scene's one event, at the point (1, 1) and the distance 1, on the wall's segment `struck`.
expected_split make_strike_split(skeleton_solver::detail::wavefront_segment struck)
{
    return expected_split{.at = make_arrival(1, 1),
                          .position = point(1, 1),
                          .edges = make_collision_pair(strike_instigator, edge_id{strike_wall.value}),
                          .kind = intersection_kind::converging,
                          .struck = struck};
}

split_result split_via_bisector(solver_state const& state, edge_id instigator, ring_direction direction)
{
    return skeleton_solver::detail::make_split_via_bisector(state, make_collision_pair(instigator, strike_to_end),
                                                            direction);
}

split_result split_from_wall(solver_state const& state, edge_id instigator)
{
    return skeleton_solver::detail::make_split_from_wall(state, instigator_id{instigator}, strike_wall);
}

// The L's vertex 3 against wall 5, the cross -0.5 (-0.707 of the unit bisector): the travel (2 * 1 - 0 * 1) / 1 is 2,
// the point (1, 1) and the distance 1. Bisector 6 is turned to (0.25, 0.5) so that its end of wall 5 lies at (0.5, 1).
void check_incenter_worked_example()
{
    solver_state state = make_l_split_state();
    skeleton_solver::detail::get_edge(state.graph, edge_id{6}).basis = point(0.25, 0.5);
    split_result const result = skeleton_solver::detail::make_split_via_bisector(
        state, make_collision_pair(edge_id{9}, edge_id{6}), ring_direction::clockwise);
    expect_split(result, expected_split{.at = make_arrival(1, 1),
                                        .position = point(1, 1),
                                        .edges = make_collision_pair(edge_id{9}, edge_id{5}),
                                        .kind = intersection_kind::converging,
                                        .struck = make_struck_segment(exterior_id{5}, edge_id{11}, edge_id{6})});
}

// Wall 0 is slowed to 0.5, so that moving away from the top wall would still price a point, (2, -2), that validates.
void check_behind_refuses_via_a_bisector()
{
    solver_state state = make_strike_state(point(0.5, -0.5));
    state.graph.exterior_weights[0] = 0.5;
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise));
}

// Bisector 8 leaves (2, 4) and wall 3 starts at (2, 2): only the reversed wall ray is reached, and it is from behind.
// The pricing alone refuses this too, so the row cannot show the guard apart from it (CT.R15).
void check_behind_refuses_from_a_wall()
{
    solver_state const state = make_l_split_state();
    expect_no_split(skeleton_solver::detail::make_split_from_wall(state, instigator_id{edge_id{8}}, exterior_id{3}));
}

void check_rate_spellings_differ_on_an_exact_zero_signed_zero()
{
    bisector_basis const along_wall{point(-0.5, 0)};
    wall_basis const wall{point(-1, 0)};
    expect_bits(skeleton_solver::detail::compute_incenter_rate(along_wall, wall), -0.0, "incenter rate");
    expect_bits(skeleton_solver::detail::compute_strike_rate(along_wall, wall), 0.0, "strike rate");
}

// The rates are -0.5 and 0.5 against equal weights, so the divisor is 0. Any divisor that guard lets through then
// prices a negative arrival that validation refuses, so these rows cannot show the guard apart from it (CT.R15).
void check_divisor_refuses_via_a_bisector()
{
    solver_state const state = make_strike_state(point(-0.5, 0.5));
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise));
}

void check_divisor_refuses_from_a_wall()
{
    solver_state const state = make_strike_state(point(-0.5, 0.5));
    expect_no_split(split_from_wall(state, strike_instigator));
}

// The instigator's clockwise neighbour is the first segment's `from`, so the guard refuses that segment.
void check_direct_strike_takes_the_first_segment()
{
    solver_state state = make_two_segment_strike_state();
    set_links(state, strike_instigator, clockwise_number{5}, widdershins_number{-1});
    expect_split(split_from_wall(state, strike_instigator),
                 make_strike_split(make_struck_segment(strike_wall, edge_id{5}, edge_id{6})));
}

void check_incenter_takes_the_first_unrefused_segment()
{
    solver_state state = make_two_segment_strike_state();
    set_links(state, strike_instigator, clockwise_number{5}, widdershins_number{-1});
    expect_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise),
                 make_strike_split(make_struck_segment(strike_wall, edge_id{7}, edge_id{8})));
}

// A secondary instigator from (1, 0) is struck as if its source lay on its parent's line: the arrival is 1, where its
// source offset of 1 would have made it 1.5 and the point (1.5, 0.5).
void check_direct_strike_has_no_source_offset()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const secondary = add_secondary_instigator(state);
    collision_event const found = unwrap_split(split_from_wall(state, secondary));
    EXPECT_NEAR(found.arrival.distance.value, 1.0, root_rounding);
    expect_bits(found.arrival.weight.value, 1.0, "weight");
    EXPECT_NEAR(found.position.x, 2.0, root_rounding);
    EXPECT_NEAR(found.position.y, 1.0, root_rounding);
}

// Unguarded, the incenter form prices the point (1.5, 0.5) at the distance 1.5, which validates.
void check_secondary_has_no_split_via_a_bisector()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const secondary = add_secondary_instigator(state);
    expect_no_split(split_via_bisector(state, secondary, ring_direction::clockwise));
}

// The divisor is 0, so the direct strike finds none, and the rank then refuses the incenter form. The incenter form
// is refused by the divisor as well, so the row cannot show the rank apart from it (CT.R15).
void check_secondary_has_no_incenter_after_the_direct_strike()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const secondary = add_secondary_instigator(state);
    skeleton_solver::detail::get_edge(state.graph, secondary).basis = point(-0.5, 0.5);
    expect_no_split(split_from_wall(state, secondary));
}

void check_accepted_parent_fails_without_a_direct_strike()
{
    solver_state state = make_strike_state(point(-0.5, 0.5));
    state.accepted[3] = true;
    expect_split_failure(split_from_wall(state, strike_instigator), step_failure_kind::accepted_parent);
}

void check_accepted_parent_is_ignored_by_a_direct_strike()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    state.accepted[3] = true;
    expect_split(split_from_wall(state, strike_instigator),
                 make_strike_split(make_struck_segment(strike_wall, strike_from_end, strike_to_end)));
}

void check_accepted_blocks_via_a_bisector(accepted_row const& row)
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    state.accepted[static_cast<std::size_t>(row.accepted_wall)] = true;
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise));
}

// The `to` end's widdershins parent is the struck wall for the clockwise side and its clockwise parent, wall 2, for the
// other; with wall 2 accepted only the other side is blocked.
void check_direction_names_the_side_of_the_bisector()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    state.accepted[2] = true;
    expect_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise),
                 make_strike_split(make_struck_segment(strike_wall, strike_from_end, strike_to_end)));
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::widdershins));
}

void check_exterior_target_has_no_split()
{
    solver_state const state = make_strike_state(point(0.5, 0.5));
    expect_no_split(skeleton_solver::detail::make_split_via_bisector(
        state, make_collision_pair(strike_instigator, edge_id{1}), ring_direction::clockwise));
}

// Bisector (-0.25, 0.5) from (0, 0) meets wall 1's line at (-1, 2), behind the wall's source (0, 2): the forward ray
// diverges and the reversed one converges. The strike still travels the forward ray's length, 4, to (-0.5, 1), and the
// event keeps the forward ray's kind.
void check_reversed_ray_only_keeps_the_forward_kind()
{
    solver_state const state = make_reversed_reach_state();
    expect_split(skeleton_solver::detail::make_split_from_wall(state, instigator_id{edge_id{4}}, exterior_id{1}),
                 expected_split{.at = make_arrival(1, 1),
                                .position = point(-0.5, 1),
                                .edges = make_collision_pair(edge_id{4}, edge_id{1}),
                                .kind = intersection_kind::diverging,
                                .struck = make_struck_segment(exterior_id{1}, edge_id{5}, edge_id{6})});
}

// The forward ray is parallel and unmet, (infinity, infinity), while the reversed ray reaches the line, so the direct
// strike travels -infinity and prices the arrival +infinity. Every vertex it then places is NaN, no end ray converges,
// and the call refuses without a failure. Only a secondary instigator beside a wall's source reaches this: a primary
// one is a wall's node, which canonicalisation keeps a floor away from every other.
void check_unmet_forward_ray_is_refused()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const beside = add_instigator_beside_wall_source(state);
    expect_no_split(split_from_wall(state, beside));
}

void check_broken_link_fails_via_a_bisector()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    set_links(state, strike_from_end, clockwise_number{-1}, widdershins_number{6});
    expect_split_failure(split_via_bisector(state, strike_instigator, ring_direction::clockwise),
                         step_failure_kind::broken_wavefront_link);
}

void check_broken_link_fails_from_a_wall()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    set_links(state, strike_from_end, clockwise_number{-1}, widdershins_number{6});
    expect_split_failure(split_from_wall(state, strike_instigator), step_failure_kind::broken_wavefront_link);
}
}
