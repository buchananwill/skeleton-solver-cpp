#include "graph_fixtures.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <optional>

namespace skeleton_solver_tests::detail
{
skeleton_solver::node make_node(skeleton_solver::vector2 position)
{
    return {.position = position, .in_edges = {}, .out_edges = {}};
}

skeleton_solver::interior_edge make_record(int id, culling state)
{
    return {.edge_id = skeleton_solver::edge_id{id},
            .clockwise_parent = {},
            .widdershins_parent = {},
            .length = {},
            .max_offset = std::nullopt,
            .culled = state == culling::culled};
}
}
