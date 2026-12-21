#pragma once

#include "arrival.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <optional>
#include <vector>

// The comparisons of the split rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using split_result = skeleton_solver::detail::step_result<std::optional<skeleton_solver::detail::collision_event>>;
using segment_result = skeleton_solver::detail::step_result<std::vector<skeleton_solver::detail::wavefront_segment>>;
using expected_failure =
    skeleton_solver::strong_value<struct expected_failure_tag, skeleton_solver::detail::step_failure_kind>;

struct expected_split
{
    skeleton_solver::detail::arrival at;
    skeleton_solver::vector2 position;
    skeleton_solver::detail::colliding_edges edges;
    skeleton_solver::detail::intersection_kind kind{};
    skeleton_solver::detail::wavefront_segment struck;
};

void expect_split(split_result actual, expected_split expected);
void expect_no_split(split_result actual);
void expect_split_failure(split_result actual, expected_failure expected);
// The validating segments' `from` and `to` ids in order; where the call failed, the row fails and the list is empty.
[[nodiscard]] std::vector<std::array<int, 2>> list_validating(segment_result const& actual);
void expect_segment_failure(segment_result const& actual, expected_failure expected);
}
