#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strip_options.h"
#include "skeleton_solver/strong_value.h"

#include <vector>

// strip-decomposition.ts, the runs of walls and the two measures they are merged by. Each reads a graph that has
// passed the shape and loop-tiling checks.
namespace skeleton_solver
{
struct graph;

namespace detail
{
using wall_run = std::vector<exterior_id>;
using incoming_wall = strong_value<struct incoming_wall_tag, exterior_id>;
using outgoing_wall = strong_value<struct outgoing_wall_tag, exterior_id>;
using wall_length = strong_value<struct wall_length_tag, double>;
using interior_angle = strong_value<struct interior_angle_tag, double>; // radians, in (0, 2 pi]

// groupIntoRuns: per loop, in loop order; an empty predicate stands for false and is not called.
[[nodiscard]] std::vector<wall_run> group_runs(graph const& solved, same_run_predicate const& same_run);
// mergeShortRuns, for a floor above zero; any other floor leaves the runs as they are. `runs` must be as `group_runs`
// returned them for `solved`: each holds at least one wall, and every wall lies in one of its loops.
[[nodiscard]] std::vector<wall_run> merge_short_runs(graph const& solved, std::vector<wall_run> runs,
                                                     min_edge_length floor);
// interiorAngleAt, at the target of `incoming`.
[[nodiscard]] interior_angle compute_interior_angle(graph const& solved, incoming_wall incoming,
                                                    outgoing_wall outgoing);
// exteriorEdgeLength
[[nodiscard]] wall_length compute_wall_length(graph const& solved, exterior_id wall);
}
}
