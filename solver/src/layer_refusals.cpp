#include "fp_guard.h"

#include "layer_refusals.h"

#include "coincident_events.h"
#include "collision.h"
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
#include <map>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
using ring_by_id = std::map<int, std::size_t>;

[[nodiscard]] bool has_refused_meeting(whole_merge const& whole);
[[nodiscard]] ring_by_id index_rings_by_edge(std::span<wavefront_ring const> rings);
[[nodiscard]] std::optional<std::size_t> find_ring_of(ring_by_id const& ring_of, edge_id edge);
[[nodiscard]] std::size_t count_rings_of(ring_by_id const& ring_of, coincident_merge const& merge);
[[nodiscard]] bool is_merge_unpaired(std::span<wavefront_ring const> rings, ring_by_id const& ring_of,
                                     coincident_merge const& merge);
[[nodiscard]] bool is_event_across_rings(ring_by_id const& ring_of, collision_event event);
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
    ring_by_id const ring_of = index_rings_by_edge(rings);
    std::vector<collision_event> interior;
    std::ranges::copy_if(events, std::back_inserter(interior), is_merge_event);
    step_result<std::vector<coincident_merge>> const clustered = cluster_merges(interior, state.tolerances.floor);
    if (std::holds_alternative<step_failure_kind>(clustered))
    {
        return std::get<step_failure_kind>(clustered);
    }
    auto const& merges = std::get<std::vector<coincident_merge>>(clustered);
    bool const has_unpaired_merge = std::ranges::any_of(
        merges, [rings, &ring_of](coincident_merge const& merge) { return is_merge_unpaired(rings, ring_of, merge); });
    if (has_unpaired_merge)
    {
        return step_failure_kind::merge_across_rings_unpaired;
    }
    bool const is_shared_across_rings =
        do_merges_share_an_edge(merges) && std::ranges::any_of(interior, [&ring_of](collision_event event) {
            return is_event_across_rings(ring_of, event);
        });
    if (is_shared_across_rings)
    {
        return step_failure_kind::merges_share_across_rings;
    }
    bool const has_third_front_meeting = std::ranges::any_of(events, [&merges](collision_event event) {
        return is_split_event(event) && does_split_meet_third_front(merges, event);
    });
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

// An edge on several rings maps to the last of them, as upstream's `ringOf` keeps the last index set for an id.
ring_by_id index_rings_by_edge(std::span<wavefront_ring const> rings)
{
    ring_by_id ring_of;
    for (std::size_t index = 0; index < rings.size(); ++index)
    {
        for (edge_id const edge : rings[index].value)
        {
            ring_of.insert_or_assign(edge.value, index);
        }
    }
    return ring_of;
}

std::optional<std::size_t> find_ring_of(ring_by_id const& ring_of, edge_id edge)
{
    auto const found = ring_of.find(edge.value);
    return found == ring_of.end() ? std::nullopt : std::optional<std::size_t>{found->second};
}

std::size_t count_rings_of(ring_by_id const& ring_of, coincident_merge const& merge)
{
    std::vector<std::optional<std::size_t>> touched;
    for (edge_id const edge : merge.edges)
    {
        append_if_absent(touched, find_ring_of(ring_of, edge));
    }
    return touched.size();
}

bool is_merge_unpaired(std::span<wavefront_ring const> rings, ring_by_id const& ring_of, coincident_merge const& merge)
{
    return count_rings_of(ring_of, merge) > 1 && !find_cross_ring_runs(rings, merge.edges).has_value();
}

bool is_event_across_rings(ring_by_id const& ring_of, collision_event event)
{
    return find_ring_of(ring_of, event.edges.instigator.value) != find_ring_of(ring_of, event.edges.target.value);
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
