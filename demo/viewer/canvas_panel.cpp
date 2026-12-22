#include "canvas_parts.h"
#include "panels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <algorithm>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/session.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
// The step bar and the view buttons beneath the canvas.
inline constexpr float rows_below_canvas = 2;

void frame_camera(viewer_state& state);

void draw_canvas_panel(viewer_state& state)
{
    display_scale const scale = get_style_scale();
    ImVec2 const available = ImGui::GetContentRegionAvail();
    ImVec2 const extent{available.x, available.y - (rows_below_canvas * ImGui::GetFrameHeightWithSpacing())};
    ImVec2 const corner = ImGui::GetCursorScreenPos();
    state.origin = screen_origin{
        get_canvas_point(window_position{canvas_point{.x = corner.x, .y = corner.y}}, screen_origin{}, scale)};
    state.canvas = canvas_size{.width = canvas_width{extent.x / static_cast<double>(scale.value)},
                               .height = canvas_height{extent.y / static_cast<double>(scale.value)}};
    frame_camera(state);
    // Dear ImGui takes no item of no size, and the canvas keeps its own size, which frames nothing where not positive.
    ImGui::InvisibleButton("canvas", ImVec2{(std::max)(extent.x, 1.0F), (std::max)(extent.y, 1.0F)},
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight
                               | ImGuiButtonFlags_MouseButtonMiddle);
    handle_canvas_input(state);
    std::optional<canvas_view> const view = get_canvas_view(state);
    canvas_drawing const drawing = view ? compose_canvas(state.current, *view, state.labels) : canvas_drawing{};
    paint_canvas(drawing, state.origin, state.canvas, scale);
}

canvas_point get_canvas_point(window_position at, screen_origin origin, display_scale scale)
{
    double const per_point = scale.value;
    return canvas_point{.x = (at.value.x / per_point) - origin.value.x, .y = (at.value.y / per_point) - origin.value.y};
}

// An input is framed when it is opened, or at the first frame that knows the canvas's size, and at no edit or resize
// (viewer 24).
void frame_camera(viewer_state& state)
{
    if (!std::holds_alternative<opening_kind>(state.camera))
    {
        return;
    }
    std::optional<camera> const framed =
        make_opening_camera(get_input(state.current), state.canvas, std::get<opening_kind>(state.camera));
    if (framed)
    {
        state.camera = *framed;
    }
}
}
