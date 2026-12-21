#include "arrival.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solve_stages_secondary_bisector.h"
#include "solve_stages_split_calls.h"
#include "solve_stages_split_checks.h"
#include "solve_stages_split_states.h"
#include "solver_state.h"
#include "split_offset.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::instigator_id;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::ray_basis;
using skeleton_solver::detail::ray_source;
using skeleton_solver::detail::ring_direction;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

void check_direct_strike_keeps_the_positive_zero_rate();
void check_divisor_refuses_via_a_bisector(double horizontal);
void check_divisor_refuses_from_a_wall(double horizontal);
void check_negative_arrival();
void check_weighted_strike();
void check_incenter_fallback();
void check_direct_strike_has_no_source_offset();

void add_split_offset_rows()
{
    add_test("skeleton.solve_stages.splits.direct_strike.keeps_the_positive_zero_rate_signed_zero",
             check_direct_strike_keeps_the_positive_zero_rate);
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
    add_test("skeleton.solve_stages.splits.direct_strike.has_no_source_offset",
             check_direct_strike_has_no_source_offset);
}

// A parallel instigator's zero rate towards the wall is +0 as the direct strike spells it, and so is its distance; no
// split shows the incenter form's -0 (ISSUE-split-spellings-unobservable).
void check_direct_strike_keeps_the_positive_zero_rate()
{
    solver_state const state = make_strike_state(point(0.5, 0));
    skeleton_solver::detail::ray_intersection const forward{.first = skeleton_solver::detail::first_ray_distance{2},
                                                            .second = skeleton_solver::detail::second_ray_distance{0},
                                                            .kind = intersection_kind::converging};
    std::optional<skeleton_solver::detail::split_offset> const found =
        skeleton_solver::detail::find_offset_by_direct_strike(state, instigator_id{strike_instigator}, strike_wall,
                                                              forward);
    if (!found.has_value())
    {
        ADD_FAILURE() << "no split offset where one was expected";
        return;
    }
    expect_bits(found->at.distance.value, 0.0, "distance");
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
    expect_split_failure(split_from_wall(state, strike_instigator),
                         expected_failure{step_failure_kind::broken_wavefront_link});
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
    expect_split_failure(split_from_wall(state, strike_instigator),
                         expected_failure{step_failure_kind::accepted_parent});
}

// Including the secondary source offset would price (1.5, 0.5) at distance 1.5.
void check_direct_strike_has_no_source_offset()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    edge_id const secondary = add_secondary_bisector(state, ray_source{point(1, 0)}, ray_basis{point(0.5, 0.5)});
    expect_split(split_from_wall(state, secondary),
                 make_strip_split(secondary, make_arrival(1, 1), point(2, 1), intersection_kind::converging));
}
}
