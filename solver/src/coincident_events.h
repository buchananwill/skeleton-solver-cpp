#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "step_failure.h"

#include <span>
#include <vector>

// coincident-events.ts, less chargeSitingResidual.
namespace skeleton_solver::detail
{
struct collision_event;

using merge_position = strong_value<struct merge_position_tag, vector2>;
using merge_anchor = strong_value<struct merge_anchor_tag, vector2>;

// CoincidentMerge: the edges ascend, and the anchor is the earliest arrival's position.
struct coincident_merge
{
    merge_position position;
    std::vector<edge_id> edges;
    merge_anchor anchor;
};

// clusterCoincidentMerges, whose two assertions of anchoring are the failure unanchored_merge; it takes a layer's
// interior events alone (events 50).
[[nodiscard]] step_result<std::vector<coincident_merge>> cluster_merges(std::span<collision_event const> events,
                                                                        perceptual_floor_length floor);
// coincidentEventPositions; it takes every split of a layer, those a merge has voided included (events 53).
[[nodiscard]] std::vector<vector2> find_sited_positions(std::span<collision_event const> events,
                                                        perceptual_floor_length floor);
[[nodiscard]] bool do_merges_share_an_edge(std::span<coincident_merge const> merges); // mergesShareAnEdge
}
