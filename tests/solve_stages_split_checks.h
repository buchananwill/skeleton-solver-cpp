#pragma once

#include "arrival.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "step_failure.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <optional>
#include <vector>

// The comparisons of the split rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using split_result = skeleton_solver::detail::step_result<std::optional<skeleton_solver::detail::collision_event>>;
using segment_result = skeleton_solver::detail::step_result<std::vector<skeleton_solver::detail::wavefront_segment>>;

// A split's every field: the struck segment's wall is the target.
struct expected_split
{
    skeleton_solver::detail::arrival at;
    skeleton_solver::vector2 position;
    skeleton_solver::detail::colliding_edges edges;
    skeleton_solver::detail::intersection_kind kind{};
    skeleton_solver::detail::wavefront_segment struck;
};

[[nodiscard]] skeleton_solver::detail::colliding_edges make_collision_pair(skeleton_solver::edge_id instigator,
                                                                           skeleton_solver::edge_id target);
[[nodiscard]] skeleton_solver::detail::wavefront_segment
make_struck_segment(skeleton_solver::exterior_id wall, skeleton_solver::edge_id from, skeleton_solver::edge_id to);
void expect_split(split_result const& actual, expected_split const& expected);
// A split that is there, or a failed row and a default event.
[[nodiscard]] skeleton_solver::detail::collision_event unwrap_split(split_result const& actual);
void expect_no_split(split_result const& actual);
void expect_split_failure(split_result const& actual, skeleton_solver::detail::step_failure_kind expected);
// The validating segments' `from` and `to` ids in order; where the call failed, the row fails and the list is empty.
[[nodiscard]] std::vector<std::array<int, 2>> list_validating(segment_result const& actual);
void expect_segment_failure(segment_result const& actual, skeleton_solver::detail::step_failure_kind expected);

// The rows of the two rows files, which the splits rows file registers.
void add_split_validation_rows();
void add_split_event_rows();
}
