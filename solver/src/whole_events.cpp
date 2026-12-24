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
#include "third_fronts.h"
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
[[nodiscard]] std::vector<birth_token> bear_whole_merge_births(solver_state& state, layer_links& layer,
                                                               whole_merge const& whole, merge_termination const& at);
[[nodiscard]] bool does_ring_hold_merge(wavefront_ring const& ring, coincident_merge const& merge);
[[nodiscard]] std::optional<merge_placement> find_merge_placement(std::span<wavefront_ring const> rings,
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

void attach_third_fronts(solver_state const& state, std::span<whole_merge> merges,
                         std::span<collision_event const> events)
{
    for (whole_merge& whole : merges)
    {
        whole.meeting = find_third_front(state, whole.merge, whole.placement, events);
    }
}

std::vector<birth_token> bear_whole_merge(solver_state& state, layer_links& layer, whole_merge const& whole,
                                          merge_termination const& at)
{
    std::vector<birth_token> born = bear_whole_merge_births(state, layer, whole, at);
    retire_bisectors(state, at.arrivals.value);
    return born;
}

// Decision 18's precedence; a meeting with no cut never reaches here in a solve, as the layer refused it first.
std::vector<birth_token> bear_whole_merge_births(solver_state& state, layer_links& layer, whole_merge const& whole,
                                                 merge_termination const& at)
{
    if (whole.meeting.has_value())
    {
        if (whole.meeting->cut.has_value())
        {
            return bear_merge_on_wall(state, layer, *whole.meeting->cut,
                                      wall_meeting{.position = whole.merge.position, .source = at.node});
        }
    }
    if (std::holds_alternative<cross_ring_runs>(whole.placement))
    {
        return bear_gaps(state, layer, make_merge_gaps(state.graph, std::get<cross_ring_runs>(whole.placement)),
                         at.node);
    }
    return bear_merge(state, layer,
                      ring_arrivals{.ring = std::get<wavefront_ring>(whole.placement), .arrivals = at.arrivals},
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

// A step of one ring places nothing across rings, since `find_cross_ring_runs` asks for exactly two touched rings.
std::optional<merge_placement> find_merge_placement(std::span<wavefront_ring const> rings,
                                                    coincident_merge const& merge)
{
    auto const found =
        std::ranges::find_if(rings, [&merge](wavefront_ring const& ring) { return does_ring_hold_merge(ring, merge); });
    if (found != rings.end())
    {
        return merge_placement{*found};
    }
    std::optional<cross_ring_runs> runs = find_cross_ring_runs(rings, merge.edges);
    if (!runs.has_value())
    {
        return std::nullopt;
    }
    return merge_placement{std::move(*runs)};
}

std::optional<std::vector<whole_merge>> place_merges(std::span<wavefront_ring const> rings,
                                                     std::span<coincident_merge const> merges)
{
    std::vector<whole_merge> wholes;
    for (coincident_merge const& merge : merges)
    {
        std::optional<merge_placement> placement = find_merge_placement(rings, merge);
        if (!placement.has_value())
        {
            return std::nullopt;
        }
        wholes.push_back(whole_merge{.merge = merge, .placement = std::move(*placement), .meeting = std::nullopt});
    }
    if (do_merges_share_an_edge(merges))
    {
        return std::nullopt;
    }
    return wholes;
}
}

#include "fp_guard_end.h"
