#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"

#include <optional>

// wall-time.ts: a wall's line and the wall that dates a node.
namespace skeleton_solver
{
struct graph;
struct vector2;

namespace detail
{
struct segment;
struct solver_state;

// A wall's own source and target nodes. Upstream asserts the target, and a graph from `make_exterior_graph` gives every
// wall one, so the segment degenerates to a point at the source only on a graph that has none.
[[nodiscard]] segment make_wall_segment(graph const& solved, exterior_id wall);
// distanceToWallLine: unsigned, from the wall's supporting line.
[[nodiscard]] double distance_to_wall_line(graph const& solved, exterior_id wall, vector2 point);
// inwardDistanceFromWall: signed, negative behind the wall.
[[nodiscard]] double inward_distance_from_wall(graph const& solved, exterior_id wall, vector2 point);
// datingWallOf over clockwiseParentsOf: the clockwise parent of the first incident interior edge.
[[nodiscard]] std::optional<exterior_id> find_dating_wall(graph const& solved, node_id dated);
// wallsAreAntiparallel: at the solve's angular resolution, never causality's root-of-squares form (node 8 43).
[[nodiscard]] bool are_walls_antiparallel(solver_state const& state, clockwise_parent_id clockwise,
                                          widdershins_parent_id widdershins);
}
}
