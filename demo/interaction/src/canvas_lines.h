#pragma once

#include <skeleton_solver/vector2.h>

#include <array>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo
{
enum class element_class;
}

namespace skeleton_solver_demo::detail
{
struct element_paint
{
    element_class drawn_as{};
    skeleton_solver_demo::emphasis emphasis{};
};

// The two ends of a line on the canvas before clipping, or nothing where one cannot be mapped.
using canvas_ends = std::optional<canvas_segment>;

[[nodiscard]] canvas_ends map_ends(canvas_view view, std::array<skeleton_solver::vector2, 2> ends);
// A line of zero length gives a dot, any other its part on the canvas, which may be nothing. Nothing that cannot be
// mapped is drawn, and each such line or dot is counted.
void append_line(canvas_drawing& drawing, element_paint paint, canvas_ends ends, canvas_size size);
void append_dot(canvas_drawing& drawing, element_paint paint, std::optional<canvas_point> centre);
// The middle of what append_line draws of these ends, or nothing where it draws nothing.
[[nodiscard]] std::optional<canvas_point> find_line_middle(canvas_ends ends, canvas_size size);
}
