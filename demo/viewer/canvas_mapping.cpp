#include "canvas_mapping.h"

#include "viewer_layout.h"
#include "viewer_state.h"

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
double get_points(double window_length, display_scale scale)
{
    return window_length / static_cast<double>(scale.value);
}

float get_window_length(double points, display_scale scale)
{
    return static_cast<float>(points) * scale.value;
}

screen_origin get_screen_origin(window_position corner, display_scale scale)
{
    return screen_origin{canvas_point{.x = get_points(corner.x, scale), .y = get_points(corner.y, scale)}};
}

canvas_point get_canvas_point(window_position at, screen_origin origin, display_scale scale)
{
    return canvas_point{.x = get_points(at.x, scale) - origin.value.x, .y = get_points(at.y, scale) - origin.value.y};
}

window_position get_window_position(canvas_point point, screen_origin origin, display_scale scale)
{
    auto const per_point = static_cast<double>(scale.value);
    return window_position{.x = (origin.value.x + point.x) * per_point, .y = (origin.value.y + point.y) * per_point};
}

std::optional<canvas_view> get_canvas_view(viewer_state const& state)
{
    if (!std::holds_alternative<camera>(state.camera))
    {
        return std::nullopt;
    }
    return canvas_view{.size = state.canvas, .camera = std::get<camera>(state.camera)};
}
}
