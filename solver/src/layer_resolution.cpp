#include "fp_guard.h"

#include "layer_resolution.h"

#include "coincident_events.h"
#include "collision.h"
#include "collision_event.h"
#include "collision_handling.h"
#include "event_order.h"
#include "graph_edits.h"
#include "layer_links.h"
#include "merge_types.h"
#include "several_rings.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "unaccepted_edges.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
template <std::ranges::input_range Items, typename Resolve>
    requires std::invocable<Resolve const&, std::ranges::range_value_t<Items> const&>
[[nodiscard]] std::optional<step_failure_kind> append_births(Items const& items, Resolve const& resolve,
                                                             layer_borne& borne);
[[nodiscard]] std::optional<step_failure_kind> append_event_births(solver_state& state, layer_links& layer,
                                                                   std::span<collision_event const> events,
                                                                   layer_borne& borne);
[[nodiscard]] step_result<std::vector<birth_token>> resolve_whole_merge(solver_state& state, layer_links& layer,
                                                                        whole_merge const& whole);
[[nodiscard]] std::vector<collision_event> find_sited_splits(solver_state const& state,
                                                             std::span<collision_event const> events);

step_result<layer_resolution> resolve_layer_events(solver_state const& state, std::span<wavefront_ring const> rings,
                                                   std::span<collision_event const> window)
{
    std::vector<collision_event> events{window.begin(), window.end()};
    step_result<layer_merges> whole = find_whole_events(state, rings, events);
    bool const is_refused = std::holds_alternative<layer_merges>(whole) && !std::get<layer_merges>(whole).has_value();
    if (is_refused)
    {
        events = find_earliest_moment(window);
        whole = find_whole_events(state, rings, events);
    }
    if (std::holds_alternative<step_failure_kind>(whole))
    {
        return std::get<step_failure_kind>(whole);
    }
    layer_merges merges = std::get<layer_merges>(std::move(whole));
    bool const is_whole_across_rings = has_several_rings(rings) && merges.has_value();
    if (is_whole_across_rings)
    {
        attach_third_fronts(state, *merges, events);
    }
    return layer_resolution{.events = std::move(events), .merges = std::move(merges)};
}

step_result<layer_borne> resolve_pairwise(solver_state& state, layer_links& layer,
                                          std::span<collision_event const> events)
{
    layer_borne borne;
    std::optional<step_failure_kind> const failure =
        append_event_births(state, layer, order_pairwise_events(state, events), borne);
    if (failure.has_value())
    {
        return *failure;
    }
    return borne;
}

step_result<layer_borne> resolve_whole(solver_state& state, layer_links& layer, std::span<collision_event const> events,
                                       std::span<whole_merge const> merges)
{
    layer_borne borne;
    std::optional<step_failure_kind> const merge_failure = append_births(
        merges, [&state, &layer](whole_merge const& whole) { return resolve_whole_merge(state, layer, whole); }, borne);
    if (merge_failure.has_value())
    {
        return *merge_failure;
    }
    std::optional<step_failure_kind> const split_failure =
        append_event_births(state, layer, find_sited_splits(state, events), borne);
    if (split_failure.has_value())
    {
        return *split_failure;
    }
    return borne;
}

template <std::ranges::input_range Items, typename Resolve>
    requires std::invocable<Resolve const&, std::ranges::range_value_t<Items> const&>
std::optional<step_failure_kind> append_births(Items const& items, Resolve const& resolve, layer_borne& borne)
{
    for (auto const& item : items)
    {
        step_result<std::vector<birth_token>> const born = resolve(item);
        if (std::holds_alternative<step_failure_kind>(born))
        {
            return std::get<step_failure_kind>(born);
        }
        borne.push_back(std::get<std::vector<birth_token>>(born));
    }
    return std::nullopt;
}

std::optional<step_failure_kind> append_event_births(solver_state& state, layer_links& layer,
                                                     std::span<collision_event const> events, layer_borne& borne)
{
    return append_births(
        events, [&state, &layer](collision_event const& event) { return handle_collision_event(state, layer, event); },
        borne);
}

// resolveWholeMerge: the merge's unaccepted arrivals end at one node and are accepted before the merge bears.
step_result<std::vector<birth_token>> resolve_whole_merge(solver_state& state, layer_links& layer,
                                                          whole_merge const& whole)
{
    std::vector<edge_id> arrivals = find_unaccepted(state, whole.merge.edges);
    if (arrivals.size() < 2)
    {
        return std::vector<birth_token>{};
    }
    step_result<node_id> const placed = terminate_edges_at_point(state, arrivals, whole.merge.position.value);
    if (std::holds_alternative<step_failure_kind>(placed))
    {
        return std::get<step_failure_kind>(placed);
    }
    accept_edges(state, arrivals);
    return bear_whole_merge(
        state, layer, whole,
        merge_termination{.arrivals = merge_arrivals{std::move(arrivals)}, .node = std::get<node_id>(placed)});
}

// resolveSplits up to its handling: the splits in edge-id order, each at its sited position.
std::vector<collision_event> find_sited_splits(solver_state const& state, std::span<collision_event const> events)
{
    std::vector<collision_event> splits;
    std::ranges::copy_if(events, std::back_inserter(splits), is_split_event);
    sort_stably(std::span<collision_event>{splits}, precedes_by_edge_ids);
    std::vector<vector2> const positions = find_sited_positions(splits, state.tolerances.floor);
    for (std::size_t index = 0; index < splits.size(); ++index)
    {
        splits[index].position = positions[index];
    }
    return splits;
}
}

#include "fp_guard_end.h"
