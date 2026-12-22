#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strong_value.h"
#include "wavefront_member.h"

#include <vector>

// vertex-event.ts and layer-links.ts: the structs that carry a merge's edges and gaps; their functions are
// vertex_event.h's and layer_links.h's.
namespace skeleton_solver::detail
{
using merge_arrivals = strong_value<struct merge_arrivals_tag, std::vector<edge_id>>;

struct ring_arrivals
{
    wavefront_ring ring;
    merge_arrivals arrivals;
};

using merge_run = strong_value<struct merge_run_tag, std::vector<edge_id>>; // contiguous, in its ring's clockwise order

struct merge_gap // MergeGap
{
    last_arrival_id last_arrival;
    first_departure_id first_departure;
    clockwise_parent_id clockwise_wall;
    widdershins_parent_id widdershins_wall;
};
}
