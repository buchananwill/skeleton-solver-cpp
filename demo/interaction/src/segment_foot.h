#pragma once

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo::detail
{
using squared_distance = skeleton_solver::strong_value<struct squared_distance_tag, double>;

struct segment_foot
{
    canvas_point at;
    squared_distance away;
};

[[nodiscard]] squared_distance get_squared_distance(canvas_segment ends);
// The point closest to the pointer of what the canvas draws of the line, or nothing where it draws nothing of it.
[[nodiscard]] std::optional<segment_foot> find_foot(canvas_segment line, canvas_size size, canvas_point pointer);
}
