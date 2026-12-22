#include "solved_elements.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo::detail
{
std::optional<solved_vertex> find_solved_vertex(skeleton_solver::solve_result const& result, loop_vertex vertex)
{
    std::optional<std::size_t> const loop = find_index(vertex.loop.value, result.loop_maps.size());
    if (!loop)
    {
        return std::nullopt;
    }
    skeleton_solver::loop_map const& map = result.loop_maps[*loop];
    std::optional<std::size_t> const at = find_index(vertex.vertex.value, map.vertex_to_node.size());
    if (!at)
    {
        return std::nullopt;
    }
    return solved_vertex{.node = map.vertex_to_node[*at]};
}

std::optional<skeleton_solver::edge_id> find_solved_edge(skeleton_solver::solve_result const& result, loop_edge edge)
{
    std::optional<std::size_t> const loop = find_index(edge.loop.value, result.loop_maps.size());
    if (!loop)
    {
        return std::nullopt;
    }
    skeleton_solver::loop_map const& map = result.loop_maps[*loop];
    std::optional<std::size_t> const at = find_index(edge.edge.value, map.edge_to_edge.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map.edge_to_edge[*at];
}
}
