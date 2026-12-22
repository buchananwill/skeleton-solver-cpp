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
#include <optional>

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

std::optional<loop_index> find_checked_loop(graph const& solved, exterior_id wall)
{
    auto const holds_wall = [wall](loop const& candidate) {
        return wall.value >= candidate.start.value && wall.value < candidate.start.value + candidate.count;
    };
    auto const found = std::ranges::find_if(solved.loops, holds_wall);
    if (found == solved.loops.end())
    {
        return std::nullopt;
    }
    return loop_index{static_cast<int>(std::distance(solved.loops.begin(), found))};
}

// An id past every loop, which no id of the graph's own reaches, is one past the last loop.
loop_index find_loop(graph const& solved, exterior_id wall)
{
    return find_checked_loop(solved, wall).value_or(loop_index{static_cast<int>(solved.loops.size())});
}

loop const& find_wall_loop(graph const& solved, exterior_id wall)
{
    return solved.loops[static_cast<std::size_t>(find_loop(solved, wall).value)];
}

exterior_id get_adjacent_exterior_edge(graph const& solved, exterior_id wall, ring_direction direction)
{
    loop const& around = find_wall_loop(solved, wall);
    ring_size const count{static_cast<std::size_t>(around.count)};
    auto const offset = static_cast<std::size_t>(wall.value - around.start.value);
    std::size_t const stepped =
        direction == ring_direction::clockwise ? get_next_index(offset, count) : get_previous_index(offset, count);
    return exterior_id{around.start.value + static_cast<int>(stepped)};
}

std::optional<int> count_checked_exterior_steps(graph const& solved, from_wall_id from, to_wall_id to)
{
    std::optional<loop_index> const from_loop = find_checked_loop(solved, from.value);
    std::optional<loop_index> const to_loop = find_checked_loop(solved, to.value);
    if (!from_loop.has_value() || !to_loop.has_value())
    {
        return std::nullopt;
    }
    if (*from_loop != *to_loop)
    {
        return 1;
    }
    int const count = solved.loops[static_cast<std::size_t>(from_loop->value)].count;
    return (to.value.value - from.value.value + count) % count;
}

// A wall in no loop counts as one step, as it did where only one of the two lay in none; the refusal is the checked
// form's, and bear_births makes it before a birth's parents are measured.
int count_exterior_steps(graph const& solved, from_wall_id from, to_wall_id to)
{
    return count_checked_exterior_steps(solved, from, to).value_or(1);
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
