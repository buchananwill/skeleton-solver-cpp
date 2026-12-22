#include "canvas_commands.h"
#include "canvas_input.h"
#include "canvas_mapping.h"
#include "canvas_paint.h"
#include "panels.h"
#include "style_scale.h"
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
[[nodiscard]] ImVec2 get_item_extent(ImVec2 canvas_extent);

void draw_canvas_panel(viewer_state& state)
{
    display_scale const scale = get_style_scale();
    ImVec2 const available = ImGui::GetContentRegionAvail();
    ImVec2 const extent{available.x, available.y - (rows_below_canvas * ImGui::GetFrameHeightWithSpacing())};
    ImVec2 const corner = ImGui::GetCursorScreenPos();
    state.origin = get_screen_origin(window_position{.x = corner.x, .y = corner.y}, scale);
    state.canvas = canvas_size{.width = canvas_width{get_points(extent.x, scale)},
                               .height = canvas_height{get_points(extent.y, scale)}};
    frame_camera(state);
    ImGui::InvisibleButton("canvas", get_item_extent(extent),
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight
                               | ImGuiButtonFlags_MouseButtonMiddle);
    handle_canvas_input(state);
    std::optional<canvas_view> const view = get_canvas_view(state);
    canvas_drawing const drawing = view ? compose_canvas(state.current, *view, state.labels) : canvas_drawing{};
    paint_canvas(drawing, state.origin, state.canvas, scale);
}

// An input is framed when it is opened, or at the first frame that knows the canvas's size, and at no edit or resize
// (viewer 24).
void frame_camera(viewer_state& state)
{
    if (std::holds_alternative<opening_kind>(state.camera))
    {
        adopt_camera(state,
                     make_opening_camera(get_input(state.current), state.canvas, std::get<opening_kind>(state.camera)));
    }
}

// Dear ImGui takes no item of no size.
ImVec2 get_item_extent(ImVec2 canvas_extent)
{
    return ImVec2{(std::max)(canvas_extent.x, 1.0F), (std::max)(canvas_extent.y, 1.0F)};
}
}
