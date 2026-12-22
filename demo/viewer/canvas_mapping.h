#pragma once

#include "viewer_layout.h"
#include "viewer_state.h"

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo::detail
{
// A position in Dear ImGui's units, which the display's scale turns into canvas points (viewer 25).
struct window_position
{
    double x{};
    double y{};
};

[[nodiscard]] double get_points(double window_length, display_scale scale);
[[nodiscard]] float get_window_length(double points, display_scale scale);
[[nodiscard]] screen_origin get_screen_origin(window_position corner, display_scale scale);
[[nodiscard]] canvas_point get_canvas_point(window_position at, screen_origin origin, display_scale scale);
[[nodiscard]] window_position get_window_position(canvas_point point, screen_origin origin, display_scale scale);
// Nothing until a camera is framed.
[[nodiscard]] std::optional<canvas_view> get_canvas_view(viewer_state const& state);
}
