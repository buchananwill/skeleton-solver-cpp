#include "arrival.h"
#include "collision_event.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_colliding_pair.h"
#include "solve_stages_link_states.h"
#include "solve_stages_split_checks.h"
#include "solve_stages_split_states.h"
#include "solver_state.h"
#include "split_events.h"
#include "split_offset.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::bisector_basis;
using skeleton_solver::detail::collision_target_id;
using skeleton_solver::detail::instigator_id;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::ray_basis;
using skeleton_solver::detail::ray_source;
using skeleton_solver::detail::ring_direction;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wall_basis;

struct accepted_row
{
    std::string name;
    int accepted_wall;
};

void check_incenter_worked_example();
void check_behind_refuses_via_a_bisector();
void check_behind_refuses_from_a_wall();
void check_rate_spellings_differ_on_an_exact_zero_signed_zero();
void check_divisor_refuses_via_a_bisector(double horizontal);
void check_divisor_refuses_from_a_wall(double horizontal);
void check_negative_arrival();
void check_weighted_strike();
void check_incenter_fallback();
void check_missed_supporting_line();
void check_exact_wall_source();
void check_only_segment_refused();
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

[[nodiscard]] expected_split make_strip_split(edge_id instigator, skeleton_solver::detail::arrival at,
                                              skeleton_solver::vector2 position, intersection_kind kind);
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
    add_test("skeleton.solve_stages.splits.divisor.refuses_via_a_bisector",
             [] { check_divisor_refuses_via_a_bisector(-0.5); });
    add_test("skeleton.solve_stages.splits.divisor.refuses_from_a_wall",
             [] { check_divisor_refuses_from_a_wall(-0.5); });
    add_test("skeleton.solve_stages.splits.divisor.near_zero_via_a_bisector",
             [] { check_divisor_refuses_via_a_bisector(-0.5000000000000001); });
    add_test("skeleton.solve_stages.splits.divisor.near_zero_from_a_wall",
             [] { check_divisor_refuses_from_a_wall(-0.5000000000000001); });
    add_test("skeleton.solve_stages.splits.negative.only_incenter_discards", check_negative_arrival);
    add_test("skeleton.solve_stages.splits.weighted.both_forms", check_weighted_strike);
    add_test("skeleton.solve_stages.splits.incenter.fallback_after_direct_miss", check_incenter_fallback);
    add_test("skeleton.solve_stages.splits.line.missed", check_missed_supporting_line);
    add_test("skeleton.solve_stages.splits.line.exact_wall_source", check_exact_wall_source);
    add_test("skeleton.solve_stages.splits.segment.sole_neighbour_refused", check_only_segment_refused);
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

expected_split make_strip_split(edge_id instigator, skeleton_solver::detail::arrival at,
                                skeleton_solver::vector2 position, intersection_kind kind)
{
    return expected_split{
        .at = at,
        .position = position,
        .edges = make_colliding_pair(instigator_id{instigator}, collision_target_id{edge_id{strike_wall.value}}),
        .kind = kind,
        .struck = make_struck_segment(strike_wall, segment_from_id{strike_from_end}, segment_to_id{strike_to_end})};
}

expected_split make_strike_split(skeleton_solver::detail::wavefront_segment struck)
{
    return expected_split{
        .at = make_arrival(1, 1),
        .position = point(1, 1),
        .edges = make_colliding_pair(instigator_id{strike_instigator}, collision_target_id{edge_id{strike_wall.value}}),
        .kind = intersection_kind::converging,
        .struck = struck};
}

split_result split_via_bisector(solver_state const& state, edge_id instigator, ring_direction direction)
{
    return skeleton_solver::detail::make_split_via_bisector(
        state, make_colliding_pair(instigator_id{instigator}, collision_target_id{strike_to_end}), direction);
}

split_result split_from_wall(solver_state const& state, edge_id instigator)
{
    return skeleton_solver::detail::make_split_from_wall(state, instigator_id{instigator}, strike_wall);
}

// Turning bisector 6 puts its end at (0.5, 1), so the L's worked strike lies strictly inside wall 5.
void check_incenter_worked_example()
{
    solver_state const state = make_turned_l_state();
    split_result const result = skeleton_solver::detail::make_split_via_bisector(
        state, make_colliding_pair(instigator_id{edge_id{9}}, collision_target_id{edge_id{6}}),
        ring_direction::clockwise);
    expect_split(
        result, expected_split{.at = make_arrival(1, 1),
                               .position = point(1, 1),
                               .edges = make_colliding_pair(instigator_id{edge_id{9}}, collision_target_id{edge_id{5}}),
                               .kind = intersection_kind::converging,
                               .struck = make_struck_segment(exterior_id{5}, segment_from_id{edge_id{11}},
                                                             segment_to_id{edge_id{6}})});
}

// Wall 0 is slowed to 0.5, so that moving away from the top wall would still price a point, (2, -2), that validates.
void check_behind_refuses_via_a_bisector()
{
    solver_state state = make_strike_state(point(0.5, -0.5));
    state.graph.exterior_weights[0] = 0.5;
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise));
}

// An accepted wall makes an erroneous fallback after the reversed ray strikes from behind observable.
void check_behind_refuses_from_a_wall()
{
    solver_state state = make_l_split_state();
    state.accepted[3] = true;
    expect_no_split(skeleton_solver::detail::make_split_from_wall(state, instigator_id{edge_id{8}}, exterior_id{3}));
}

void check_rate_spellings_differ_on_an_exact_zero_signed_zero()
{
    bisector_basis const along_wall{point(-0.5, 0)};
    wall_basis const wall{point(-1, 0)};
    expect_bits(skeleton_solver::detail::compute_incenter_rate(along_wall, wall), -0.0, "incenter rate");
    expect_bits(skeleton_solver::detail::compute_strike_rate(along_wall, wall), 0.0, "strike rate");
}

// A broken link exposes any attempt to validate a price inside the divisor bound.
void check_divisor_refuses_via_a_bisector(double horizontal)
{
    solver_state const state = make_broken_strike_state(point(horizontal, 0.5));
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise));
}

void check_divisor_refuses_from_a_wall(double horizontal)
{
    solver_state const state = make_broken_strike_state(point(horizontal, 0.5));
    expect_no_split(split_from_wall(state, strike_instigator));
}

void check_negative_arrival()
{
    solver_state const state = make_broken_strike_state(point(-0.25, 0.5));
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise));
    expect_split_failure(split_from_wall(state, strike_instigator), step_failure_kind::broken_wavefront_link);
}

void check_weighted_strike()
{
    solver_state state = make_strike_state(point(0.5, 0.25));
    state.graph.exterior_weights[0] = 2;
    state.graph.exterior_weights[1] = 3;
    expected_split const expected =
        make_strip_split(strike_instigator, make_arrival(1, 2), point(1, 0.5), intersection_kind::converging);
    expect_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise), expected);
    expect_split(split_from_wall(state, strike_instigator), expected);
}

// The direct price rounds the end beyond convergence while the incenter price keeps it just inside.
void check_incenter_fallback()
{
    solver_state state = make_strike_state(point(0.46999999999999986, 0.47));
    state.graph.nodes[2].position.x = 1;
    expect_split(split_from_wall(state, strike_instigator),
                 make_strip_split(strike_instigator, make_arrival(0.9999999999999999, 1),
                                  point(0.9999999999999999, 1.0000000000000002), intersection_kind::converging));
    state.accepted[3] = true;
    expect_split_failure(split_from_wall(state, strike_instigator), step_failure_kind::accepted_parent);
}

void check_missed_supporting_line()
{
    solver_state state = make_strike_state(point(0.5, 0));
    state.accepted[3] = true;
    expect_no_split(split_from_wall(state, strike_instigator));
}

void check_exact_wall_source()
{
    solver_state const state = make_broken_strike_state(point(0, 0.5));
    expect_split_failure(split_from_wall(state, strike_instigator), step_failure_kind::broken_wavefront_link);
}

void check_only_segment_refused()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    set_links(state, strike_instigator, clockwise_number{5}, widdershins_number{-1});
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::clockwise));
}

// The instigator's clockwise neighbour is the first segment's `from`, so the guard refuses that segment.
void check_direct_strike_takes_the_first_segment()
{
    solver_state const state = make_refused_first_segment_state();
    expect_split(
        split_from_wall(state, strike_instigator),
        make_strike_split(make_struck_segment(strike_wall, segment_from_id{edge_id{5}}, segment_to_id{edge_id{6}})));
}

void check_incenter_takes_the_first_unrefused_segment()
{
    solver_state const state = make_refused_first_segment_state();
    expect_split(
        split_via_bisector(state, strike_instigator, ring_direction::clockwise),
        make_strike_split(make_struck_segment(strike_wall, segment_from_id{edge_id{7}}, segment_to_id{edge_id{8}})));
}

// Including the secondary source offset would price (1.5, 0.5) at distance 1.5.
void check_direct_strike_has_no_source_offset()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const secondary = add_secondary_instigator(state, ray_source{point(1, 0)}, ray_basis{point(0.5, 0.5)});
    expect_split(split_from_wall(state, secondary),
                 make_strip_split(secondary, make_arrival(1, 1), point(2, 1), intersection_kind::converging));
}

// Unguarded, the incenter form prices the point (1.5, 0.5) at the distance 1.5, which validates.
void check_secondary_has_no_split_via_a_bisector()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const secondary = add_secondary_instigator(state, ray_source{point(1, 0)}, ray_basis{point(0.5, 0.5)});
    expect_no_split(split_via_bisector(state, secondary, ring_direction::clockwise));
}

// The zero divisor forces a direct miss and the accepted parent would fail a primary fallback.
void check_secondary_has_no_incenter_after_the_direct_strike()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const secondary = add_secondary_instigator(state, ray_source{point(1, 0)}, ray_basis{point(-0.5, 0.5)});
    state.accepted[3] = true;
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
                 make_strike_split(
                     make_struck_segment(strike_wall, segment_from_id{strike_from_end}, segment_to_id{strike_to_end})));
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
                 make_strike_split(
                     make_struck_segment(strike_wall, segment_from_id{strike_from_end}, segment_to_id{strike_to_end})));
    expect_no_split(split_via_bisector(state, strike_instigator, ring_direction::widdershins));
    expect_split(skeleton_solver::detail::make_split_via_bisector(
                     state, make_colliding_pair(instigator_id{strike_instigator}, collision_target_id{strike_from_end}),
                     ring_direction::widdershins),
                 make_strike_split(
                     make_struck_segment(strike_wall, segment_from_id{strike_from_end}, segment_to_id{strike_to_end})));
}

void check_exterior_target_has_no_split()
{
    solver_state const state = make_strike_state(point(0.5, 0.5));
    expect_no_split(skeleton_solver::detail::make_split_via_bisector(
        state, make_colliding_pair(instigator_id{strike_instigator}, collision_target_id{edge_id{1}}),
        ring_direction::clockwise));
}

// A strike behind the wall source keeps the diverging classification of the forward ray.
void check_reversed_ray_only_keeps_the_forward_kind()
{
    solver_state const state = make_reversed_reach_state();
    expect_split(split_from_wall(state, strike_instigator),
                 make_strip_split(strike_instigator, make_arrival(1, 1), point(-0.5, 1), intersection_kind::diverging));
}

// Near the wall source only the reversed ray reaches, leaving an infinite forward travel.
void check_unmet_forward_ray_is_refused()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const beside = add_secondary_instigator(state, ray_source{point(0, 1.9999995)}, ray_basis{point(-1, 1e-9)});
    expect_no_split(split_from_wall(state, beside));
}

void check_broken_link_fails_via_a_bisector()
{
    solver_state const state = make_broken_strike_state(point(0.5, 0.5));
    expect_split_failure(split_via_bisector(state, strike_instigator, ring_direction::clockwise),
                         step_failure_kind::broken_wavefront_link);
}

void check_broken_link_fails_from_a_wall()
{
    solver_state const state = make_broken_strike_state(point(0.5, 0.5));
    expect_split_failure(split_from_wall(state, strike_instigator), step_failure_kind::broken_wavefront_link);
}
}
