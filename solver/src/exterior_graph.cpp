#include "fp_guard.h"

#include "exterior_graph.h"

#include "boundary.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "graph_edits.h"
#include "ring.h"
#include "segment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/vector2.h"
#include "vector_math.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

namespace skeleton_solver::detail
{
void add_exterior_edge(graph& built, exterior_id source);

graph make_exterior_graph(prepared_boundary const& prepared)
{
    graph built{.nodes = {},
                .edges = {},
                .interior_edges = {},
                .exterior_weights = prepared.weights,
                .loops = prepared.loops,
                .num_exterior_nodes = static_cast<int>(prepared.vertices.size())};
    for (vector2 const& position : prepared.vertices)
    {
        built.nodes.push_back(node{.position = position, .in_edges = {}, .out_edges = {}});
    }
    for (int source = 0; source < built.num_exterior_nodes; ++source)
    {
        add_exterior_edge(built, exterior_id{source});
    }
    return built;
}

// An id past every loop, which no id of the graph's own reaches, is one past the last loop.
loop_index find_loop(graph const& solved, exterior_id wall)
{
    auto const holds_wall = [wall](loop const& candidate) {
        return wall.value >= candidate.start.value && wall.value < candidate.start.value + candidate.count;
    };
    auto const found = std::ranges::find_if(solved.loops, holds_wall);
    return loop_index{static_cast<int>(std::distance(solved.loops.begin(), found))};
}

exterior_id get_adjacent_exterior_edge(graph const& solved, exterior_id wall, ring_direction direction)
{
    loop const& around = solved.loops[static_cast<std::size_t>(find_loop(solved, wall).value)];
    ring_size const count{static_cast<std::size_t>(around.count)};
    auto const offset = static_cast<std::size_t>(wall.value - around.start.value);
    std::size_t const stepped =
        direction == ring_direction::clockwise ? get_next_index(offset, count) : get_previous_index(offset, count);
    return exterior_id{around.start.value + static_cast<int>(stepped)};
}

int count_exterior_steps(graph const& solved, exterior_id from, exterior_id to)
{
    loop_index const loop_of_from = find_loop(solved, from);
    if (loop_of_from != find_loop(solved, to))
    {
        return 1;
    }
    int const count = solved.loops[static_cast<std::size_t>(loop_of_from.value)].count;
    int steps = 0;
    for (exterior_id wall = from; wall != to && steps < count; ++steps)
    {
        wall = get_adjacent_exterior_edge(solved, wall, ring_direction::clockwise);
    }
    return steps;
}

void add_exterior_edge(graph& built, exterior_id source)
{
    exterior_id const target = get_adjacent_exterior_edge(built, source, ring_direction::clockwise);
    node_id const source_node = to_node_id(source);
    node_id const target_node = to_node_id(target);
    vector2 const basis = make_basis(segment{.start = segment_start{get_node(built, source_node).position},
                                             .end = segment_end{get_node(built, target_node).position}});
    built.edges.push_back(edge{.source = source_node, .target = target_node, .basis = basis});
    get_node(built, source_node).out_edges.value.push_back(to_edge_id(source));
    add_in_edge(get_node(built, target_node), to_edge_id(source));
}
}

#include "fp_guard_end.h"
