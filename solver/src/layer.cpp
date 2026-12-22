#include "fp_guard.h"

#include "layer.h"

#include "coincident_events.h"
#include "collision.h"
#include "collision_event.h"
#include "collision_handling.h"
#include "event_order.h"
#include "graph_edits.h"
#include "layer_births.h"
#include "layer_children.h"
#include "layer_events.h"
#include "layer_links.h"
#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "step_input.h"
#include "terminal_ladder.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// Each event's births, in the order the events were resolved.
using layer_borne = std::vector<std::vector<birth_token>>;

// The layer's final event set, and its merges where it is resolved whole.
struct layer_resolution
{
    std::vector<collision_event> events;
    std::optional<std::vector<whole_merge>> merges; // absent where the events are resolved pairwise
};

[[nodiscard]] step_result<std::optional<collision_event>> climb_ladder_for_layer(solver_state& state,
                                                                                 std::span<edge_id const> members);
[[nodiscard]] step_result<layer_resolution> resolve_layer_events(solver_state const& state,
                                                                 std::span<wavefront_ring const> rings,
                                                                 std::span<collision_event const> window);
[[nodiscard]] std::optional<step_failure_kind>
resolve_each(solver_state& state, layer_links& layer, std::span<collision_event const> events, layer_borne& borne);
[[nodiscard]] step_result<layer_borne> resolve_pairwise(solver_state& state, layer_links& layer,
                                                        std::span<collision_event const> events);
[[nodiscard]] step_result<std::vector<birth_token>> resolve_whole_merge(solver_state& state, layer_links& layer,
                                                                        whole_merge const& whole);
[[nodiscard]] std::vector<collision_event> find_sited_splits(solver_state const& state,
                                                             std::span<collision_event const> events);
[[nodiscard]] step_result<layer_borne> resolve_whole(solver_state& state, layer_links& layer,
                                                     std::span<collision_event const> events,
                                                     std::span<whole_merge const> merges);

step_result<std::vector<step_input>> handle_layer(solver_state& state, step_input const& input,
                                                  std::span<wavefront_ring const> rings)
{
    layer_links layer;
    step_result<std::vector<collision_event>> const gathered = create_collisions(state, input.members);
    if (std::holds_alternative<step_failure_kind>(gathered))
    {
        return std::get<step_failure_kind>(gathered);
    }
    auto const& collisions = std::get<std::vector<collision_event>>(gathered);
    std::vector<collision_event> window = select_layer_window(collisions);
    // The ladder is for a step with no event: a window can be empty beside events, where no arrival compares.
    if (collisions.empty())
    {
        step_result<std::optional<collision_event>> const climbed = climb_ladder_for_layer(state, input.members);
        if (std::holds_alternative<step_failure_kind>(climbed))
        {
            return std::get<step_failure_kind>(climbed);
        }
        auto const& completion = std::get<std::optional<collision_event>>(climbed);
        if (!completion.has_value())
        {
            return std::vector<step_input>{};
        }
        window.push_back(*completion);
    }
    step_result<layer_resolution> const resolved = resolve_layer_events(state, rings, window);
    if (std::holds_alternative<step_failure_kind>(resolved))
    {
        return std::get<step_failure_kind>(resolved);
    }
    auto const& [events, merges] = std::get<layer_resolution>(resolved);
    step_result<layer_borne> const borne =
        merges.has_value() ? resolve_whole(state, layer, events, *merges) : resolve_pairwise(state, layer, events);
    if (std::holds_alternative<step_failure_kind>(borne))
    {
        return std::get<step_failure_kind>(borne);
    }
    step_result<layer_births> const births = bear_births(state, layer, input.members, std::get<layer_borne>(borne));
    if (std::holds_alternative<step_failure_kind>(births))
    {
        return std::get<step_failure_kind>(births);
    }
    return find_children_of_one_ring(state, std::get<layer_births>(births));
}

// terminalLadderLayer: the completion event that becomes the layer, or none where a closure finished the step.
step_result<std::optional<collision_event>> climb_ladder_for_layer(solver_state& state,
                                                                   std::span<edge_id const> members)
{
    std::optional<terminal_rung> const rung = climb_terminal_ladder(state, members);
    if (!rung.has_value())
    {
        return step_failure_kind::no_layer_event;
    }
    if (std::holds_alternative<colliding_edges>(*rung))
    {
        return std::optional<collision_event>{price_head_on_pair(state, std::get<colliding_edges>(*rung))};
    }
    std::optional<step_failure_kind> const failure = apply_closure(state, members, std::get<closure_position>(*rung));
    if (failure.has_value())
    {
        return *failure;
    }
    return std::optional<collision_event>{};
}

// resolveLayerEvents: a window that cannot be whole is narrowed to its earliest moment and asked again.
step_result<layer_resolution> resolve_layer_events(solver_state const& state, std::span<wavefront_ring const> rings,
                                                   std::span<collision_event const> window)
{
    std::vector<collision_event> events{window.begin(), window.end()};
    step_result<std::optional<std::vector<whole_merge>>> whole = find_whole_events(state, rings, events);
    bool const is_refused = std::holds_alternative<std::optional<std::vector<whole_merge>>>(whole)
                            && !std::get<std::optional<std::vector<whole_merge>>>(whole).has_value();
    if (is_refused)
    {
        events = find_earliest_moment(window);
        whole = find_whole_events(state, rings, events);
    }
    if (std::holds_alternative<step_failure_kind>(whole))
    {
        return std::get<step_failure_kind>(whole);
    }
    return layer_resolution{.events = std::move(events),
                            .merges = std::get<std::optional<std::vector<whole_merge>>>(std::move(whole))};
}

// Each event resolved in the order given, its births appended to `borne`.
std::optional<step_failure_kind> resolve_each(solver_state& state, layer_links& layer,
                                              std::span<collision_event const> events, layer_borne& borne)
{
    for (collision_event const& event : events)
    {
        step_result<std::vector<birth_token>> const born = handle_collision_event(state, layer, event);
        if (std::holds_alternative<step_failure_kind>(born))
        {
            return std::get<step_failure_kind>(born);
        }
        borne.push_back(std::get<std::vector<birth_token>>(born));
    }
    return std::nullopt;
}

step_result<layer_borne> resolve_pairwise(solver_state& state, layer_links& layer,
                                          std::span<collision_event const> events)
{
    layer_borne borne;
    std::optional<step_failure_kind> const failure =
        resolve_each(state, layer, order_pairwise_events(state, events), borne);
    if (failure.has_value())
    {
        return *failure;
    }
    return borne;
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
    sort_stably(std::span<collision_event>{splits}, [](collision_event const& first, collision_event const& second) {
        return compare_edge_ids(first.edges, second.edges) < 0;
    });
    std::vector<vector2> const positions = find_sited_positions(splits, state.tolerances.floor);
    for (std::size_t index = 0; index < splits.size(); ++index)
    {
        splits[index].position = positions[index];
    }
    return splits;
}

// resolveWhole: every merge in the resolution's order, then every split.
step_result<layer_borne> resolve_whole(solver_state& state, layer_links& layer, std::span<collision_event const> events,
                                       std::span<whole_merge const> merges)
{
    layer_borne borne;
    for (whole_merge const& whole : merges)
    {
        step_result<std::vector<birth_token>> const born = resolve_whole_merge(state, layer, whole);
        if (std::holds_alternative<step_failure_kind>(born))
        {
            return std::get<step_failure_kind>(born);
        }
        borne.push_back(std::get<std::vector<birth_token>>(born));
    }
    std::optional<step_failure_kind> const failure =
        resolve_each(state, layer, find_sited_splits(state, events), borne);
    if (failure.has_value())
    {
        return *failure;
    }
    return borne;
}
}

#include "fp_guard_end.h"
