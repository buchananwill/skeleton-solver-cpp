#include "block_ids.h"

namespace skeleton_solver_oracle::detail
{
id_range make_ids_below(int end)
{
    return id_range{.first = first_live_id{0}, .end = live_id_end{end}};
}

block_ids make_block_ids(node_range nodes, edge_range edges, exterior_count exterior)
{
    return block_ids{.nodes = nodes,
                     .edges = edges,
                     .interiors = interior_range{{.first = first_live_id{exterior.value}, .end = edges.value.end}}};
}
}
