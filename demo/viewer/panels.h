#pragma once

#include "viewer_layout.h"

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_demo::detail
{
void draw_viewer(viewer_state& state);
void draw_canvas_panel(viewer_state& state);
void draw_step_bar(viewer_state& state);
void draw_view_buttons(viewer_state& state);
void draw_edit_buttons(viewer_state& state);
// The display's scale as the style holds it: Dear ImGui's units to a canvas point.
[[nodiscard]] display_scale get_style_scale();
}
