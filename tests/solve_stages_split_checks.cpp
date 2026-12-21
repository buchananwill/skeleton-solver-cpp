#include "solve_stages_split_checks.h"

#include "arrival.h"
#include "collision_event.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::exterior_id;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wavefront_segment;

wavefront_segment make_struck_segment(exterior_id wall, skeleton_solver::detail::segment_from_id from,
                                      skeleton_solver::detail::segment_to_id to)
{
    return wavefront_segment{.wall = wall, .from = from, .to = to};
}

void expect_split(split_result actual, expected_split expected)
{
    collision_event const found = unwrap_split(actual);
    expect_same_arrival(found.arrival, expected.at);
    expect_same_vector(found.position, expected.position, "position");
    EXPECT_EQ(found.edges.instigator.value.value, expected.edges.instigator.value.value);
    EXPECT_EQ(found.edges.target.value.value, expected.edges.target.value.value);
    EXPECT_EQ(found.intersection, expected.kind);
    EXPECT_EQ(found.type, skeleton_solver::detail::collision_type::interior_against_exterior);
    if (!found.struck_segment.has_value())
    {
        ADD_FAILURE() << "no struck segment";
        return;
    }
    wavefront_segment const struck = *found.struck_segment;
    EXPECT_EQ(struck.wall.value, expected.struck.wall.value);
    EXPECT_EQ(struck.from.value.value, expected.struck.from.value.value);
    EXPECT_EQ(struck.to.value.value, expected.struck.to.value.value);
}

collision_event unwrap_split(split_result actual)
{
    bool const is_split = std::holds_alternative<std::optional<collision_event>>(actual)
                          && std::get<std::optional<collision_event>>(actual).has_value();
    EXPECT_TRUE(is_split) << "no split where one was expected";
    return is_split ? *std::get<std::optional<collision_event>>(actual) : collision_event{};
}

void expect_no_split(split_result actual)
{
    ASSERT_TRUE(std::holds_alternative<std::optional<collision_event>>(actual)) << "a failure where no split was due";
    EXPECT_FALSE(std::get<std::optional<collision_event>>(actual).has_value());
}

void expect_split_failure(split_result actual, step_failure_kind expected)
{
    ASSERT_TRUE(std::holds_alternative<step_failure_kind>(actual)) << "a result where a failure was expected";
    EXPECT_EQ(std::get<step_failure_kind>(actual), expected);
}

std::vector<std::array<int, 2>> list_validating(segment_result const& actual)
{
    std::vector<std::array<int, 2>> listed;
    bool const is_list = std::holds_alternative<std::vector<wavefront_segment>>(actual);
    EXPECT_TRUE(is_list) << "a failure where segments were expected";
    if (!is_list)
    {
        return listed;
    }
    std::ranges::transform(
        std::get<std::vector<wavefront_segment>>(actual), std::back_inserter(listed),
        [](wavefront_segment segment) { return std::array<int, 2>{segment.from.value.value, segment.to.value.value}; });
    return listed;
}

void expect_segment_failure(segment_result const& actual, step_failure_kind expected)
{
    ASSERT_TRUE(std::holds_alternative<step_failure_kind>(actual)) << "segments where a failure was expected";
    EXPECT_EQ(std::get<step_failure_kind>(actual), expected);
}
}
