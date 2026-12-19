#include "fp_guard.h"

#include "exterior_graph.h"

#include "boundary.h"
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
#include <array>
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

// Each edge's target is the source of the next edge of its own loop.
void add_exterior_edge(graph& built, exterior_id source)
{
    exterior_id const target = get_adjacent_exterior_edge(built, source, ring_direction::clockwise);
    auto const source_index = static_cast<std::size_t>(source.value);
    auto const target_index = static_cast<std::size_t>(target.value);
    vector2 const basis = make_basis(segment{.start = segment_start{built.nodes[source_index].position},
                                             .end = segment_end{built.nodes[target_index].position}});
    built.edges.push_back(edge{.source = node_id{source.value}, .target = node_id{target.value}, .basis = basis});
    built.nodes[source_index].out_edges.value.push_back(edge_id{source.value});
    std::array<edge_id, 1> const arriving{edge_id{source.value}};
    add_in_edges(built.nodes[target_index], arriving);
}
}

#include "fp_guard_end.h"
