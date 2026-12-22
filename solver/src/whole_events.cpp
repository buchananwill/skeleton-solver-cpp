#include "fp_guard.h"

#include "whole_events.h"

#include "coincident_events.h"
#include "collision_event.h"
#include "cross_ring_runs.h"
#include "layer_links.h"
#include "membership.h"
#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "step_failure.h"
#include "vertex_event.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] step_result<std::vector<birth_token>>
bear_placement(solver_state& state, layer_links& layer, merge_placement const& placement, merge_termination const& at);
[[nodiscard]] bool is_merge_event(collision_event event);
[[nodiscard]] bool does_ring_hold_merge(wavefront_ring const& ring, coincident_merge const& merge);
[[nodiscard]] std::optional<whole_merge> place_merge(std::span<wavefront_ring const> rings,
                                                     coincident_merge const& merge);
[[nodiscard]] std::optional<std::vector<whole_merge>> place_merges(std::span<wavefront_ring const> rings,
                                                                   std::span<coincident_merge const> merges);

step_result<std::optional<std::vector<whole_merge>>> find_whole_events(solver_state const& state,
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
    return place_merges(rings, std::get<std::vector<coincident_merge>>(clustered));
}

step_result<std::vector<birth_token>> bear_whole_merge(solver_state& state, layer_links& layer,
                                                       whole_merge const& whole, merge_termination const& at)
{
    step_result<std::vector<birth_token>> born = bear_placement(state, layer, whole.placement, at);
    if (std::holds_alternative<std::vector<birth_token>>(born))
    {
        retire_bisectors(state, at.arrivals.value);
    }
    return born;
}

step_result<std::vector<birth_token>> bear_placement(solver_state& state, layer_links& layer,
                                                     merge_placement const& placement, merge_termination const& at)
{
    if (!std::holds_alternative<wavefront_ring>(placement))
    {
        return step_failure_kind::several_rings;
    }
    return bear_merge(state, layer, ring_arrivals{.ring = std::get<wavefront_ring>(placement), .arrivals = at.arrivals},
                      at.node);
}

bool is_merge_event(collision_event event)
{
    return event.type == collision_type::interior_pair || event.type == collision_type::interior_non_adjacent;
}

bool does_ring_hold_merge(wavefront_ring const& ring, coincident_merge const& merge)
{
    return std::ranges::all_of(merge.edges, [&ring](edge_id edge) { return contains_value(ring.value, edge); });
}

// A merge on no one ring is not whole: the layers of a step of one ring have no other placement.
std::optional<whole_merge> place_merge(std::span<wavefront_ring const> rings, coincident_merge const& merge)
{
    auto const found =
        std::ranges::find_if(rings, [&merge](wavefront_ring const& ring) { return does_ring_hold_merge(ring, merge); });
    if (found == rings.end())
    {
        return std::nullopt;
    }
    return whole_merge{.merge = merge, .placement = merge_placement{*found}, .meeting = std::nullopt};
}

std::optional<std::vector<whole_merge>> place_merges(std::span<wavefront_ring const> rings,
                                                     std::span<coincident_merge const> merges)
{
    std::vector<whole_merge> wholes;
    for (coincident_merge const& merge : merges)
    {
        std::optional<whole_merge> placed = place_merge(rings, merge);
        if (!placed.has_value())
        {
            return std::nullopt;
        }
        wholes.push_back(std::move(*placed));
    }
    if (do_merges_share_an_edge(merges))
    {
        return std::nullopt;
    }
    return wholes;
}
}

#include "fp_guard_end.h"
