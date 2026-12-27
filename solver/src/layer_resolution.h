#pragma once

#include "collision_event.h"
#include "step_failure.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <optional>
#include <span>
#include <vector>

// algorithm-complex-cases.ts: resolveLayerEvents, resolvePairwise and resolveWhole.
namespace skeleton_solver::detail
{
struct layer_links;
struct solver_state;

// Each event's births, in the order the events were resolved.
using layer_borne = std::vector<std::vector<birth_token>>;
using layer_merges = std::optional<std::vector<whole_merge>>; // absent where the events are resolved pairwise

// The layer's final event set, and its merges where it is resolved whole.
struct layer_resolution
{
    std::vector<collision_event> events;
    layer_merges merges;
};

// resolveLayerEvents: a window that cannot be whole is narrowed to its earliest moment and asked again; on a step of
// several rings each merge of a whole resolution takes its third front, read before any event resolves.
[[nodiscard]] step_result<layer_resolution> resolve_layer_events(solver_state const& state,
                                                                 std::span<wavefront_ring const> rings,
                                                                 std::span<collision_event const> window);
// resolvePairwise
[[nodiscard]] step_result<layer_borne> resolve_pairwise(solver_state& state, layer_links& layer,
                                                        std::span<collision_event const> events);
// resolveWhole: every merge in the resolution's order, then every split of `events`.
[[nodiscard]] step_result<layer_borne> resolve_whole(solver_state& state, layer_links& layer,
                                                     std::span<collision_event const> events,
                                                     std::span<whole_merge const> merges);
}
