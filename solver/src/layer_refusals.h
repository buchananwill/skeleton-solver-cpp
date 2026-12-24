#pragma once

#include "step_failure.h"
#include "wavefront_member.h"

#include <optional>
#include <span>

// whole-events.ts wholeLayerRefusal and pairwiseLayerRefusal: what a layer of several rings still refuses, asked once
// its event set is final and before its first event is resolved.
namespace skeleton_solver::detail
{
struct collision_event;
struct solver_state;
struct whole_merge;

// third_front_refused, by the first merge whose third front has no cut.
[[nodiscard]] std::optional<step_failure_kind> find_whole_layer_refusal(std::span<whole_merge const> merges);
// merge_across_rings_unpaired, merges_share_across_rings, then split_meets_third_front; unanchored_merge is the
// clustering's failure. A bisector on no ring counts as on one and the same ring, as upstream's absent map entries do.
[[nodiscard]] std::optional<step_failure_kind> find_pairwise_layer_refusal(solver_state const& state,
                                                                           std::span<wavefront_ring const> rings,
                                                                           std::span<collision_event const> events);
}
