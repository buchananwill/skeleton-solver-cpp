#include "fp_guard.h"

#include "layer_refusals.h"

#include "coincident_events.h"
#include "collision_event.h"
#include "cross_ring_runs.h"
#include "membership.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "step_failure.h"
#include "third_fronts.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] bool has_refused_meeting(whole_merge const& whole);
[[nodiscard]] std::optional<std::size_t> find_ring_of(std::span<wavefront_ring const> rings, edge_id edge);
[[nodiscard]] std::size_t count_rings_of(std::span<wavefront_ring const> rings, coincident_merge const& merge);
[[nodiscard]] bool is_merge_unpaired(std::span<wavefront_ring const> rings, coincident_merge const& merge);
[[nodiscard]] bool is_event_across_rings(std::span<wavefront_ring const> rings, collision_event event);
[[nodiscard]] bool does_split_meet_third_front(std::span<coincident_merge const> merges, collision_event split);

std::optional<step_failure_kind> find_whole_layer_refusal(std::span<whole_merge const> merges)
{
    if (!std::ranges::any_of(merges, has_refused_meeting))
    {
        return std::nullopt;
    }
    return step_failure_kind::third_front_refused;
}

std::optional<step_failure_kind> find_pairwise_layer_refusal(solver_state const& state,
                                                             std::span<wavefront_ring const> rings,
                                                             std::span<collision_event const> events)
{
    std::vector<collision_event> interior;
    std::ranges::copy_if(events, std::back_inserter(interior), is_merge_event);
    step_result<std::vector<coincident_merge>> const clustered = cluster_merges(interior, state.tolerances.floor);
    if (std::holds_alternative<step_failure_kind>(clustered))
    {
        return std::get<step_failure_kind>(clustered);
    }
    auto const& merges = std::get<std::vector<coincident_merge>>(clustered);
    bool const has_unpaired_merge =
        std::ranges::any_of(merges, [rings](coincident_merge const& merge) { return is_merge_unpaired(rings, merge); });
    if (has_unpaired_merge)
    {
        return step_failure_kind::merge_across_rings_unpaired;
    }
    bool const is_shared_across_rings =
        do_merges_share_an_edge(merges) && std::ranges::any_of(interior, [rings](collision_event event) {
            return is_event_across_rings(rings, event);
        });
    if (is_shared_across_rings)
    {
        return step_failure_kind::merges_share_across_rings;
    }
    bool const has_third_front_meeting = std::ranges::any_of(
        events, [&merges](collision_event split) { return does_split_meet_third_front(merges, split); });
    if (has_third_front_meeting)
    {
        return step_failure_kind::split_meets_third_front;
    }
    return std::nullopt;
}

bool has_refused_meeting(whole_merge const& whole)
{
    return whole.meeting.has_value() && !whole.meeting->cut.has_value();
}

// The last ring that holds the edge, as upstream's map keeps the last index set for an id.
std::optional<std::size_t> find_ring_of(std::span<wavefront_ring const> rings, edge_id edge)
{
    std::optional<std::size_t> found;
    for (std::size_t index = 0; index < rings.size(); ++index)
    {
        if (contains_value(rings[index].value, edge))
        {
            found = index;
        }
    }
    return found;
}

// Every bisector on no ring counts as on one and the same ring, as upstream's set holds `undefined` once.
std::size_t count_rings_of(std::span<wavefront_ring const> rings, coincident_merge const& merge)
{
    std::vector<std::optional<std::size_t>> touched;
    for (edge_id const edge : merge.edges)
    {
        std::optional<std::size_t> const ring = find_ring_of(rings, edge);
        if (!contains_value(touched, ring))
        {
            touched.push_back(ring);
        }
    }
    return touched.size();
}

bool is_merge_unpaired(std::span<wavefront_ring const> rings, coincident_merge const& merge)
{
    return count_rings_of(rings, merge) > 1 && !find_cross_ring_runs(rings, merge.edges).has_value();
}

bool is_event_across_rings(std::span<wavefront_ring const> rings, collision_event event)
{
    return find_ring_of(rings, event.edges.instigator.value) != find_ring_of(rings, event.edges.target.value);
}

// The split is read against the first merge holding its instigator, and no other.
bool does_split_meet_third_front(std::span<coincident_merge const> merges, collision_event split)
{
    auto const found = std::ranges::find_if(merges, [split](coincident_merge const& merge) {
        return contains_value(merge.edges, split.edges.instigator.value);
    });
    return found != merges.end() && meets_third_front(split, *found);
}
}

#include "fp_guard_end.h"
