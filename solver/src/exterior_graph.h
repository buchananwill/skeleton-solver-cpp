#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/strong_value.h"

// graph-helpers.ts
namespace skeleton_solver
{
struct graph;
struct loop;

namespace detail
{
struct prepared_boundary;

enum class ring_direction { clockwise, widdershins }; // SkeletonDirection
using from_wall_id = strong_value<struct from_wall_id_tag, exterior_id>;
using to_wall_id = strong_value<struct to_wall_id_tag, exterior_id>;

// initBoundingPolygon
[[nodiscard]] graph make_exterior_graph(prepared_boundary const& prepared);
// loopOfExteriorEdge
[[nodiscard]] loop_index find_loop(graph const& solved, exterior_id wall);
[[nodiscard]] loop const& find_wall_loop(graph const& solved, exterior_id wall);
[[nodiscard]] exterior_id get_adjacent_exterior_edge(graph const& solved, exterior_id wall, ring_direction direction);
// exteriorGap, in clockwise steps round the loop from `from` to `to`; 1 across two loops.
[[nodiscard]] int count_exterior_steps(graph const& solved, from_wall_id from, to_wall_id to);
}
}
