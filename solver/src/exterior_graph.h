#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/strong_value.h"

#include <optional>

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
// loopOfExteriorEdge, refusing as upstream does by returning nothing where `wall` lies in no loop: a negative id, one
// past the exterior walls, or any id of a graph with no loops.
[[nodiscard]] std::optional<loop_index> find_checked_loop(graph const& solved, exterior_id wall);
// The same for a wall that lies in a loop; an id in none gives one past the last loop, and `find_wall_loop` of it reads
// past the loops, so only an id of the graph's own is given to it.
[[nodiscard]] loop_index find_loop(graph const& solved, exterior_id wall);
[[nodiscard]] loop const& find_wall_loop(graph const& solved, exterior_id wall);
[[nodiscard]] exterior_id get_adjacent_exterior_edge(graph const& solved, exterior_id wall, ring_direction direction);
// exteriorGap, in clockwise steps round the loop from `from` to `to`; 1 across two loops. Nothing where either wall
// lies in no loop, as upstream refuses it.
[[nodiscard]] std::optional<int> count_checked_exterior_steps(graph const& solved, from_wall_id from, to_wall_id to);
// The same, counting a wall in no loop as 1, for a caller whose walls are already known to lie in loops.
[[nodiscard]] int count_exterior_steps(graph const& solved, from_wall_id from, to_wall_id to);
}
}
