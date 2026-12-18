#pragma once

#include "ring.h"
#include "skeleton_solver/canonical_polygon.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

// boundary-stage.ts, the loop table and buildLoopMap
namespace skeleton_solver
{
struct loop_map;

namespace detail
{
enum class winding_reversal { kept, reversed };

// Where edge `edge` of an m-ring goes when the ring is reversed: (m - 2 - edge) mod m.
[[nodiscard]] std::size_t mirror_edge_index(std::size_t edge, ring_size count);
[[nodiscard]] std::vector<loop> build_loop_table(std::span<std::vector<vector2> const> wound_rings);
// `index_remap` keeps at least one vertex, and `wound_count` is the number it keeps.
[[nodiscard]] loop_map build_loop_map(std::span<std::optional<canonical_vertex_index> const> index_remap,
                                      int wound_count, exterior_id start, winding_reversal reversal);
}
}
