#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <cstddef>
#include <span>
#include <vector>

// flat-rings.ts: the rings a layer of several rings leaves flat, tested and closed in their step.
namespace skeleton_solver::detail
{
struct layer_reading;
struct solver_state;

using plan_node = strong_value<struct plan_node_tag, int>; // an index into a plan's nodes
[[nodiscard]] std::size_t to_node_index(plan_node node);
[[nodiscard]] plan_node to_plan_node(std::size_t index);

// FlatStretch: a stretch between two plan nodes, covered once each way (SSC.D327).
struct flat_stretch
{
    plan_node from;
    plan_node to;
    clockwise_parent_id clockwise_wall;     // the front running from `from` to `to`
    widdershins_parent_id widdershins_wall; // the front running back
};

// levelEnd's entry: the plan node a level member runs to.
struct level_end
{
    edge_id member;
    plan_node end;
};

using ridge_stretches = strong_value<struct ridge_stretches_tag, std::vector<flat_stretch>>; // not stretches' type

// FlatRingPlan
struct flat_ring_plan
{
    wavefront_ring ring;
    std::vector<vector2> nodes;     // each node's seed
    std::vector<plan_node> node_of; // by ring index
    std::vector<flat_stretch> stretches;
    std::vector<level_end> level_ends; // in insertion order
    ridge_stretches ridges;            // the stretches no level member runs along
};

// flatRingVerdict: `polygon` is the ring's, one position for each member, as ring_components.h places it; a failure
// is the kind of the first clause the ring fails.
[[nodiscard]] step_result<flat_ring_plan> find_flat_ring_plan(solver_state const& state, wavefront_ring const& ring,
                                                              layer_reading const& at,
                                                              std::span<vector2 const> polygon);
// closeFlatRings: every candidate is tested before any is closed; gives the ids closed.
[[nodiscard]] step_result<std::vector<edge_id>>
close_flat_rings(solver_state& state, std::span<wavefront_ring const> rings, layer_reading const& at);
}
