#pragma once

#include <skeleton_solver/strong_value.h>

namespace skeleton_solver_oracle::detail
{
using first_live_id = skeleton_solver::strong_value<struct first_live_id_tag, int>;
using live_id_end = skeleton_solver::strong_value<struct live_id_end_tag, int>;
using block_place = skeleton_solver::strong_value<struct block_place_tag, int>;
using exterior_count = skeleton_solver::strong_value<struct exterior_count_tag, int>;

// The ids a block's counts leave live: from the first, below the end.
struct id_range
{
    first_live_id first;
    live_id_end end;
};

using node_range = skeleton_solver::strong_value<struct node_range_tag, id_range>;
using edge_range = skeleton_solver::strong_value<struct edge_range_tag, id_range>;
using interior_range = skeleton_solver::strong_value<struct interior_range_tag, id_range>;

struct block_ids
{
    node_range nodes;
    edge_range edges;
    interior_range interiors;
};

[[nodiscard]] id_range make_ids_below(int end);
// The interior edges are those from the exterior count, which the caller holds to the edge count before using them.
[[nodiscard]] block_ids make_block_ids(node_range nodes, edge_range edges, exterior_count exterior);
}
