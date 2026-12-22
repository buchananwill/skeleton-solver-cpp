#include "solve_stages_pricing_checks.h"

#include "arrival.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_colliding_pair.h"
#include "solve_stages_hand_events.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_target_id;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::instigator_id;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::wavefront_segment;

skeleton_solver::detail::colliding_edges make_edge_pair(hand_instigator instigator, hand_target target)
{
    return make_colliding_pair(instigator_id{edge_id{instigator.value}}, collision_target_id{edge_id{target.value}});
}

expected_event make_crossing_event(arrival at, collision_type type)
{
    return expected_event{.at = at,
                          .position = point(1, 1),
                          .edges = make_edge_pair(hand_instigator{4}, hand_target{5}),
                          .kind = intersection_kind::converging,
                          .type = type,
                          .struck = std::nullopt};
}

expected_event make_wall_one_strike(collision_type type)
{
    return expected_event{.at = make_arrival(1, 1),
                          .position = point(1, 1),
                          .edges = make_edge_pair(hand_instigator{4}, hand_target{1}),
                          .kind = intersection_kind::converging,
                          .type = type,
                          .struck = wavefront_segment{.wall = exterior_id{1},
                                                      .from = segment_from_id{edge_id{5}},
                                                      .to = segment_to_id{edge_id{6}}}};
}

expected_event make_wall_two_strike(collision_type type)
{
    return expected_event{.at = make_arrival(4, 1),
                          .position = point(4, 4),
                          .edges = make_edge_pair(hand_instigator{4}, hand_target{2}),
                          .kind = intersection_kind::diverging,
                          .type = type,
                          .struck = wavefront_segment{.wall = exterior_id{2},
                                                      .from = segment_from_id{edge_id{6}},
                                                      .to = segment_to_id{edge_id{7}}}};
}

std::vector<collision_event> unwrap_events(priced_events const& actual)
{
    bool const is_priced = std::holds_alternative<std::vector<collision_event>>(actual);
    EXPECT_TRUE(is_priced) << "a failure where events were expected";
    return is_priced ? std::get<std::vector<collision_event>>(actual) : std::vector<collision_event>{};
}

void expect_event(collision_event const& actual, expected_event const& expected)
{
    expect_same_arrival(actual.arrival, expected.at);
    expect_same_vector(actual.position, expected.position, "position");
    EXPECT_EQ(actual.edges.instigator.value.value, expected.edges.instigator.value.value);
    EXPECT_EQ(actual.edges.target.value.value, expected.edges.target.value.value);
    EXPECT_EQ(actual.intersection, expected.kind);
    EXPECT_EQ(actual.type, expected.type);
    ASSERT_EQ(actual.struck_segment.has_value(), expected.struck.has_value());
    bool const is_either_absent = !expected.struck.has_value() || !actual.struck_segment.has_value();
    if (is_either_absent)
    {
        return;
    }
    wavefront_segment const& found = *actual.struck_segment;
    wavefront_segment const& wanted = *expected.struck;
    EXPECT_EQ(found.wall.value, wanted.wall.value);
    EXPECT_EQ(found.from.value.value, wanted.from.value.value);
    EXPECT_EQ(found.to.value.value, wanted.to.value.value);
}

void expect_events(priced_events const& actual, std::vector<expected_event> const& expected)
{
    std::vector<collision_event> const events = unwrap_events(actual);
    ASSERT_EQ(events.size(), expected.size());
    for (std::size_t index = 0; index < events.size(); ++index)
    {
        SCOPED_TRACE("event " + std::to_string(index));
        expect_event(events[index], expected[index]);
    }
}

void expect_no_events(priced_events const& actual)
{
    EXPECT_TRUE(unwrap_events(actual).empty());
}

void expect_types(priced_events const& actual, std::vector<collision_type> const& expected)
{
    std::vector<collision_event> const events = unwrap_events(actual);
    ASSERT_EQ(events.size(), expected.size());
    for (std::size_t index = 0; index < events.size(); ++index)
    {
        EXPECT_EQ(events[index].type, expected[index]) << "event " << index;
    }
}
}
