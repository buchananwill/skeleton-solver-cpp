#pragma once

#include "arrival.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "step_failure.h"

#include <skeleton_solver/vector2.h>

#include <optional>
#include <vector>

// The calls and comparisons of the pricing and memo rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using priced_events = skeleton_solver::detail::step_result<std::vector<skeleton_solver::detail::collision_event>>;

struct expected_event
{
    skeleton_solver::detail::arrival at;
    skeleton_solver::vector2 position;
    skeleton_solver::detail::colliding_edges edges;
    skeleton_solver::detail::intersection_kind kind{};
    skeleton_solver::detail::collision_type type{};
    std::optional<skeleton_solver::detail::wavefront_segment> struck;
};

[[nodiscard]] skeleton_solver::detail::colliding_edges make_edge_pair(int instigator, int target);
// The events a call priced; where it failed, the row fails and the list is empty.
[[nodiscard]] std::vector<skeleton_solver::detail::collision_event> unwrap_events(priced_events const& actual);
void expect_event(skeleton_solver::detail::collision_event const& actual, expected_event const& expected);
void expect_events(priced_events const& actual, std::vector<expected_event> const& expected);
void expect_no_events(priced_events const& actual);
void expect_types(priced_events const& actual, std::vector<skeleton_solver::detail::collision_type> const& expected);
}
