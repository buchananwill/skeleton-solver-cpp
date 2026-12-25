#include "fp_guard.h"

#include "ring_children.h"

#include "arrival.h"
#include "arrivals.h"
#include "collision_event.h"
#include "flat_rings.h"
#include "layer_births.h"
#include "layer_children.h"
#include "membership.h"
#include "ring_components.h"
#include "skeleton_solver/element_ids.h"
#include "step_failure.h"
#include "step_input.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <iterator>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::vector<wavefront_ring> find_unclosed_rings(std::span<wavefront_ring const> rings,
                                                              std::span<edge_id const> closed);
[[nodiscard]] child_group make_component_group(ring_component const& component);

layer_time find_layer_time(std::span<collision_event const> events)
{
    arrival earliest = events.front().arrival;
    // A loop, not `min_element` (node 7 47): the comparison computes on a double, which stays out of a standard
    // algorithm.
    for (collision_event const& event : events.subspan(1))
    {
        if (compare_by_arrival(event.arrival, earliest) == arrival_order::earlier)
        {
            earliest = event.arrival;
        }
    }
    return layer_time{get_time(earliest)};
}

step_result<std::vector<step_input>> close_rings_into_children(solver_state& state, step_input const& input,
                                                               std::span<collision_event const> events,
                                                               layer_births const& births)
{
    if (events.empty())
    {
        return step_failure_kind::no_final_event;
    }
    layer_reading const at{
        .time = find_layer_time(events),
        .newborn = newborn_ids{find_values_outside<edge_id>(births.outgoing, excluded_values<edge_id>{input.members})}};
    std::vector<wavefront_ring> const remaining_rings = find_rings_among(state, births.outgoing);
    step_result<std::vector<edge_id>> const closing = close_flat_rings(state, remaining_rings, at);
    if (std::holds_alternative<step_failure_kind>(closing))
    {
        return std::get<step_failure_kind>(closing);
    }
    auto const& closed = std::get<std::vector<edge_id>>(closing);
    step_result<std::vector<ring_component>> const components =
        find_ring_components(state, find_unclosed_rings(remaining_rings, closed), at);
    if (std::holds_alternative<step_failure_kind>(components))
    {
        return std::get<step_failure_kind>(components);
    }
    std::vector<child_group> groups;
    std::ranges::transform(std::get<std::vector<ring_component>>(components), std::back_inserter(groups),
                           make_component_group);
    return order_child_steps(groups, find_values_outside<edge_id>(births.outgoing, excluded_values<edge_id>{closed}),
                             births.partitions);
}

// A ring is closed whole, so its first member answers for it; find_rings_among never gives an empty ring.
std::vector<wavefront_ring> find_unclosed_rings(std::span<wavefront_ring const> rings, std::span<edge_id const> closed)
{
    std::vector<wavefront_ring> unclosed;
    std::ranges::copy_if(rings, std::back_inserter(unclosed),
                         [closed](wavefront_ring const& ring) { return !contains_value(closed, ring.value.front()); });
    return unclosed;
}

child_group make_component_group(ring_component const& component)
{
    std::vector<edge_id> members = component.outer.value;
    for (wavefront_ring const& ring : component.inner)
    {
        members.insert(members.end(), ring.value.begin(), ring.value.end());
    }
    return child_group{std::move(members)};
}
}

#include "fp_guard_end.h"
