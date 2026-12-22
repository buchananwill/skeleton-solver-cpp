#pragma once

#include <skeleton_solver/element_ids.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver_demo::detail
{
struct graph_node
{
    skeleton_solver::node_id node{};
    std::optional<canvas_point> at; // nothing where the node cannot be mapped
};

// The nodes that are not exterior ones, those the canvas draws a dot for.
[[nodiscard]] std::vector<graph_node> make_graph_nodes(skeleton_solver::graph const& graph, canvas_view view);
[[nodiscard]] std::optional<canvas_point> map_node(canvas_view view, skeleton_solver::graph const& graph,
                                                   skeleton_solver::node_id node);
// How many of the node ids from 0 are exterior nodes, never more than the graph holds.
[[nodiscard]] int get_exterior_node_count(skeleton_solver::graph const& graph);
// The same of the edge ids.
[[nodiscard]] int get_exterior_edge_count(skeleton_solver::graph const& graph);
}
