#include "fp_guard.h"

#include "loop_maps.h"

#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/loop_map.h"
#include "skeleton_solver/vector2.h"

#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// One loop's solved ring, and how canonical indices reach it.
struct solved_ring
{
    int count{};
    winding_reversal reversal{};
};

[[nodiscard]] int find_solved_vertex(solved_ring ring, int canonical);
[[nodiscard]] int find_solved_edge(solved_ring ring, int canonical);
[[nodiscard]] int find_last_survivor(std::span<std::optional<canonical_vertex_index> const> index_remap);

std::vector<loop> build_loop_table(std::span<std::vector<vector2> const> solved_loops)
{
    std::vector<loop> table;
    table.reserve(solved_loops.size());
    int start = 0;
    for (auto const& ring : solved_loops)
    {
        auto const count = static_cast<int>(ring.size());
        table.push_back(loop{.start = exterior_id{start}, .count = count});
        start += count;
    }
    return table;
}

loop_map build_loop_map(std::span<std::optional<canonical_vertex_index> const> index_remap, int solved_count,
                        exterior_id start, winding_reversal reversal)
{
    solved_ring const ring{.count = solved_count, .reversal = reversal};
    loop_map map{.vertex_to_node = {}, .edge_to_edge = {}, .reversed = reversal == winding_reversal::reversed};
    map.vertex_to_node.reserve(index_remap.size());
    map.edge_to_edge.reserve(index_remap.size());
    // The vertex an edge leaves from: its own where it survived, else the nearest survivor before it, cyclically.
    int carrier = find_last_survivor(index_remap);
    for (auto const& canonical : index_remap)
    {
        std::optional<node_id> node;
        if (canonical)
        {
            carrier = canonical->value;
            node = node_id{start.value + find_solved_vertex(ring, carrier)};
        }
        map.vertex_to_node.push_back(node);
        map.edge_to_edge.emplace_back(start.value + find_solved_edge(ring, carrier));
    }
    return map;
}

int find_solved_vertex(solved_ring ring, int canonical)
{
    return ring.reversal == winding_reversal::reversed ? ring.count - 1 - canonical : canonical;
}

int find_solved_edge(solved_ring ring, int canonical)
{
    return ring.reversal == winding_reversal::reversed ? (ring.count - 2 - canonical + ring.count) % ring.count
                                                       : canonical;
}

int find_last_survivor(std::span<std::optional<canonical_vertex_index> const> index_remap)
{
    int found = 0;
    for (auto const& canonical : index_remap)
    {
        if (canonical)
        {
            found = canonical->value;
        }
    }
    return found;
}
}

#include "fp_guard_end.h"
