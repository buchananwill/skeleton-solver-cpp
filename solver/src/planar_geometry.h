#pragma once

#include "geometry_roles.h"
#include "segment.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"

#include <optional>
#include <span>

// planar-geometry.ts
namespace skeleton_solver::detail
{
using first_segment_parameter = strong_value<struct first_segment_parameter_tag, double>;
using second_segment_parameter = strong_value<struct second_segment_parameter_tag, double>;

struct segment_intersection
{
    first_segment_parameter first;
    second_segment_parameter second;
    vector2 point;
};

[[nodiscard]] std::optional<segment_intersection> intersect_segments(segment const& first, segment const& second);
[[nodiscard]] double signed_area(std::span<vector2 const> ring);
[[nodiscard]] perimeter_length ring_perimeter(std::span<vector2 const> ring);
[[nodiscard]] bool is_clockwise(std::span<vector2 const> ring);
[[nodiscard]] bool is_point_in_polygon(vector2 point, std::span<vector2 const> ring);
[[nodiscard]] double distance_to_supporting_line(vector2 point, segment const& line);
[[nodiscard]] double distance_to_segment(vector2 point, segment const& target);
}
