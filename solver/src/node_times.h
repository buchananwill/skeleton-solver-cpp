#pragma once

#include "skeleton_solver/graph.h"
#include "skeleton_solver/node_offsets.h"

// offset-projection.ts: the time of every node, and the largest.
namespace skeleton_solver::detail
{
// computeNodeOffsets past its check: the graph must have passed check_graph_shape.
[[nodiscard]] node_offsets find_node_offsets(graph const& solved);
// largestOffset over every present time.
[[nodiscard]] offset_time find_largest_offset(node_offsets const& offsets);
}
