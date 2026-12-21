#pragma once

#include "arrival.h"
#include "collision.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "solve_stages_hand_events.h"

#include <skeleton_solver/vector2.h>

#include <optional>
#include <vector>

// The calls and comparisons of the pricing and memo rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::priced_events;

struct expected_event
{
    skeleton_solver::detail::arrival at;
    skeleton_solver::vector2 position;
    skeleton_solver::detail::colliding_edges edges;
    skeleton_solver::detail::intersection_kind kind{};
    skeleton_solver::detail::collision_type type{};
    std::optional<skeleton_solver::detail::wavefront_segment> struck;
};

[[nodiscard]] skeleton_solver::detail::colliding_edges make_edge_pair(hand_instigator instigator, hand_target target);
// Both rays of the crossing state meet at (1, 1), two along each of their bases, so each arrives at distance 1.
[[nodiscard]] expected_event make_crossing_event(skeleton_solver::detail::arrival at,
                                                 skeleton_solver::detail::collision_type type);
// The double-strike state's strike of wall 1 by 4, at (1, 1) at offset 1.
[[nodiscard]] expected_event make_wall_one_strike(skeleton_solver::detail::collision_type type);
// The double-strike state's strike of wall 2 by 4, at (4, 4) at offset 4.
[[nodiscard]] expected_event make_wall_two_strike(skeleton_solver::detail::collision_type type);
// The events a call priced; where it failed, the row fails and the list is empty.
[[nodiscard]] std::vector<skeleton_solver::detail::collision_event> unwrap_events(priced_events const& actual);
void expect_event(skeleton_solver::detail::collision_event const& actual, expected_event const& expected);
void expect_events(priced_events const& actual, std::vector<expected_event> const& expected);
void expect_no_events(priced_events const& actual);
void expect_types(priced_events const& actual, std::vector<skeleton_solver::detail::collision_type> const& expected);
}
