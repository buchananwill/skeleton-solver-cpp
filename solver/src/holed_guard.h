#pragma once

#include "geometry_roles.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/strong_value.h"

#include <vector>

// holed-guard.ts holedSkeletonViolations, over a unit-space graph, wall-time.ts gapOnFasterWall, and solve-entry.ts
// verifySolvedGraph's holed branch.
namespace skeleton_solver
{
struct diagnostic;
struct graph;

namespace detail
{
struct wall_reading // WallReading: a point's distance from a wall's supporting line, beside that wall's weight
{
    double distance{};
    edge_weight weight;
};
using later_wall_reading = strong_value<struct later_wall_reading_tag, wall_reading>;
using earlier_wall_reading = strong_value<struct earlier_wall_reading_tag, wall_reading>;

// How much later `later` is than `earlier`, stated on the faster wall; negative where `later` is in fact the earlier.
[[nodiscard]] double measure_gap_on_faster_wall(later_wall_reading later, earlier_wall_reading earlier);
// The findings in decision 38's order, every one blocking but `holed_unculled_self_loop`; the floor is in unit space.
[[nodiscard]] std::vector<diagnostic> find_holed_violations(graph const& solved, perceptual_floor_length floor);
// Those findings on a graph of more than one loop, and none on any other.
[[nodiscard]] std::vector<diagnostic> find_violations_if_holed(graph const& solved, perceptual_floor_length floor);
}
}
