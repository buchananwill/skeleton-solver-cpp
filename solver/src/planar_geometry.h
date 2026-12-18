#pragma once

#include "geometry_roles.h"

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <span>

// planar-geometry.ts
namespace skeleton_solver::detail
{
struct segment;

using first_segment_parameter = strong_value<struct first_segment_parameter_tag, double>;
using second_segment_parameter = strong_value<struct second_segment_parameter_tag, double>;

struct segment_intersection
{
    first_segment_parameter first;
    second_segment_parameter second;
    vector2 point;
};

[[nodiscard]] std::size_t get_next_index(std::size_t index, std::size_t count); // around a ring
[[nodiscard]] double compute_distance(vector2 from, vector2 to);
[[nodiscard]] std::optional<segment_intersection> intersect_segments(segment first, segment second);
[[nodiscard]] double compute_signed_area(std::span<vector2 const> ring);
[[nodiscard]] perimeter_length compute_ring_perimeter(std::span<vector2 const> ring);
[[nodiscard]] bool is_clockwise(std::span<vector2 const> ring);
[[nodiscard]] bool is_point_in_polygon(vector2 point, std::span<vector2 const> ring);
[[nodiscard]] double compute_distance_to_supporting_line(vector2 point, segment line);
[[nodiscard]] double compute_distance_to_segment(vector2 point, segment target);
}
