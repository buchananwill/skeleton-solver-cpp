#pragma once

#include "geometry_roles.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <optional>
#include <span>

// polygon-decomposition.ts
namespace skeleton_solver::detail
{
struct segment;

using first_edge_index = strong_value<struct first_edge_index_tag, int>;
using second_edge_index = strong_value<struct second_edge_index_tag, int>;

// CrossingPoint's two edges.
struct loop_crossing
{
    first_edge_index first;
    second_edge_index second;
};

[[nodiscard]] segment get_ring_edge(std::span<vector2 const> ring, std::size_t index);
[[nodiscard]] bool is_crossing_away_from_ends(segment first, segment second, perceptual_floor_length floor);
[[nodiscard]] bool is_endpoint_touch(double parameter, segment_length length, perceptual_floor_length floor);
[[nodiscard]] std::optional<loop_crossing> find_first_crossing(std::span<vector2 const> ring,
                                                               perceptual_floor_length floor);
}
