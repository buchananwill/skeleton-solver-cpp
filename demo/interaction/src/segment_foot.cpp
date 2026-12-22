#include "segment_foot.h"

#include "canvas_arithmetic.h"
#include "canvas_lines.h"

#include <algorithm>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] canvas_point find_closest_point(canvas_segment drawn, canvas_point pointer);

squared_distance get_squared_distance(canvas_segment ends)
{
    canvas_point const span{.x = ends[1].x - ends[0].x, .y = ends[1].y - ends[0].y};
    return squared_distance{get_dot_product(span, span)};
}

// The drawn part is measured, not the whole line, whose squared length can overflow.
std::optional<segment_foot> find_foot(canvas_segment line, canvas_size size, canvas_point pointer)
{
    std::optional<drawn_part> const part = find_drawn_part(line, size);
    if (!part)
    {
        return std::nullopt;
    }
    canvas_point const at = std::holds_alternative<canvas_point>(*part)
                                ? std::get<canvas_point>(*part)
                                : find_closest_point(std::get<canvas_segment>(*part), pointer);
    return segment_foot{.at = at, .away = get_squared_distance({at, pointer})};
}

canvas_point find_closest_point(canvas_segment drawn, canvas_point pointer)
{
    canvas_point const span{.x = drawn[1].x - drawn[0].x, .y = drawn[1].y - drawn[0].y};
    canvas_point const to_pointer{.x = pointer.x - drawn[0].x, .y = pointer.y - drawn[0].y};
    double const length_squared = get_dot_product(span, span);
    double const share =
        length_squared > 0 ? std::clamp(get_dot_product(to_pointer, span) / length_squared, 0.0, 1.0) : 0.0;
    return get_point_along(drawn[0], canvas_direction{span}, share);
}
}
