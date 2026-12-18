#include "fp_guard.h"

#include "loop_maps.h"

#include "ring.h"
#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/loop_map.h"
#include "skeleton_solver/vector2.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
struct wound_ring
{
    int count{};
    winding_reversal reversal{};
};

[[nodiscard]] int find_wound_vertex(wound_ring ring, canonical_vertex_index canonical);
[[nodiscard]] int find_wound_edge(wound_ring ring, canonical_vertex_index canonical);
[[nodiscard]] canonical_vertex_index
find_last_survivor(std::span<std::optional<canonical_vertex_index> const> index_remap);

std::size_t mirror_edge_index(std::size_t edge, ring_size count)
{
    return (2 * count.value - 2 - edge) % count.value;
}

std::vector<loop> build_loop_table(std::span<std::vector<vector2> const> wound_rings)
{
    std::vector<loop> table;
    table.reserve(wound_rings.size());
    int start = 0;
    for (auto const& ring : wound_rings)
    {
        auto const count = static_cast<int>(ring.size());
        table.push_back(loop{.start = exterior_id{start}, .count = count});
        start += count;
    }
    return table;
}

loop_map build_loop_map(std::span<std::optional<canonical_vertex_index> const> index_remap, int wound_count,
                        exterior_id start, winding_reversal reversal)
{
    wound_ring const ring{.count = wound_count, .reversal = reversal};
    loop_map map{.vertex_to_node = {}, .edge_to_edge = {}, .reversed = reversal == winding_reversal::reversed};
    map.vertex_to_node.reserve(index_remap.size());
    map.edge_to_edge.reserve(index_remap.size());
    // The vertex an edge leaves from: its own where it survived, else the nearest survivor before it, cyclically.
    canonical_vertex_index carrier = find_last_survivor(index_remap);
    for (auto const& canonical : index_remap)
    {
        std::optional<node_id> node;
        if (canonical)
        {
            carrier = *canonical;
            node = node_id{start.value + find_wound_vertex(ring, carrier)};
        }
        map.vertex_to_node.push_back(node);
        map.edge_to_edge.emplace_back(start.value + find_wound_edge(ring, carrier));
    }
    return map;
}

int find_wound_vertex(wound_ring ring, canonical_vertex_index canonical)
{
    return ring.reversal == winding_reversal::reversed ? ring.count - 1 - canonical.value : canonical.value;
}

int find_wound_edge(wound_ring ring, canonical_vertex_index canonical)
{
    if (ring.reversal == winding_reversal::kept)
    {
        return canonical.value;
    }
    ring_size const count{static_cast<std::size_t>(ring.count)};
    return static_cast<int>(mirror_edge_index(static_cast<std::size_t>(canonical.value), count));
}

canonical_vertex_index find_last_survivor(std::span<std::optional<canonical_vertex_index> const> index_remap)
{
    std::ranges::reverse_view backwards{index_remap};
    std::ranges::iterator_t<decltype(backwards)> const found = std::ranges::find_if(
        backwards, [](std::optional<canonical_vertex_index> const& canonical) { return canonical.has_value(); });
    return found == backwards.end() ? canonical_vertex_index{0} : **found;
}
}

#include "fp_guard_end.h"
