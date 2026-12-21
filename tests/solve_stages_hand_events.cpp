#include "solve_stages_hand_events.h"

#include "collision_event.h"
#include "solve_stages_arrival_values.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::detail::collision_event make_hand_event(hand_event described);

skeleton_solver::detail::collision_event make_hand_event(hand_event described)
{
    return skeleton_solver::detail::collision_event{
        .arrival = make_arrival(described.distance.value, described.weight.value),
        .position = described.position,
        .edges = {.instigator =
                      skeleton_solver::detail::instigator_id{skeleton_solver::edge_id{described.instigator.value}},
                  .target =
                      skeleton_solver::detail::collision_target_id{skeleton_solver::edge_id{described.target.value}}},
        .intersection = {},
        .type = described.type,
        .struck_segment = std::nullopt};
}

std::vector<skeleton_solver::detail::collision_event> make_hand_events(std::vector<hand_event> const& described)
{
    std::vector<skeleton_solver::detail::collision_event> events;
    for (hand_event const& event : described)
    {
        events.push_back(make_hand_event(event));
    }
    return events;
}

std::vector<edge_pair> list_edge_pairs(std::span<skeleton_solver::detail::collision_event const> events)
{
    std::vector<edge_pair> pairs;
    for (skeleton_solver::detail::collision_event const& event : events)
    {
        pairs.push_back({event.edges.instigator.value.value, event.edges.target.value.value});
    }
    return pairs;
}
}
