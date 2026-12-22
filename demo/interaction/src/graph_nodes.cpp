#include "graph_nodes.h"

#include "id_count.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <vector>

namespace skeleton_solver_demo::detail
{
std::vector<graph_node> make_graph_nodes(skeleton_solver::graph const& graph, canvas_view view)
{
    std::vector<graph_node> nodes;
    for (int at = get_exterior_node_count(graph); at < get_id_count(graph.nodes.size()); ++at)
    {
        nodes.push_back({.node = skeleton_solver::node_id{at},
                         .at = map_to_canvas(view, graph.nodes[static_cast<std::size_t>(at)].position)});
    }
    return nodes;
}

std::optional<canvas_point> map_node(canvas_view view, skeleton_solver::graph const& graph,
                                     skeleton_solver::node_id node)
{
    std::optional<std::size_t> const at = find_index(node.value, graph.nodes.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_to_canvas(view, graph.nodes[*at].position);
}

int get_exterior_node_count(skeleton_solver::graph const& graph)
{
    return std::clamp(graph.num_exterior_nodes, 0, get_id_count(graph.nodes.size()));
}

// An exterior node and its edge share one id, so the node count ranges both.
int get_exterior_edge_count(skeleton_solver::graph const& graph)
{
    return std::clamp(graph.num_exterior_nodes, 0, get_id_count(graph.edges.size()));
}
}
