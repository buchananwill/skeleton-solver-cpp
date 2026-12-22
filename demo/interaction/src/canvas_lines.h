#pragma once

#include <skeleton_solver/vector2.h>

#include <array>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <variant>

namespace skeleton_solver_demo
{
struct canvas_drawing;
enum class element_class;
enum class emphasis;
}

namespace skeleton_solver_demo::detail
{
struct element_paint
{
    element_class drawn_as{};
    skeleton_solver_demo::emphasis emphasis{};
};

using drawn_part = std::variant<canvas_point, canvas_segment>;

// The two ends of a line on the canvas before clipping, or nothing where one cannot be mapped.
[[nodiscard]] std::optional<canvas_segment> map_ends(canvas_view view, std::array<skeleton_solver::vector2, 2> ends);
// A line of zero length gives a dot and one that cannot be mapped is counted, while one wholly off the canvas is
// dropped uncounted.
void append_line(canvas_drawing& drawing, element_paint paint, std::optional<canvas_segment> ends, canvas_size size);
void append_dot(canvas_drawing& drawing, element_paint paint, std::optional<canvas_point> centre);
// The dot or the clipped segment that append_line draws of a line, or nothing where the line is wholly off the canvas.
[[nodiscard]] std::optional<drawn_part> find_drawn_part(canvas_segment line, canvas_size size);
// The middle of what append_line draws of these ends, or nothing where it draws nothing.
[[nodiscard]] std::optional<canvas_point> find_line_middle(std::optional<canvas_segment> ends, canvas_size size);
}
