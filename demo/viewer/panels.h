#pragma once

#include "viewer_layout.h"

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_demo::detail
{
void draw_viewer(viewer_state& state);
void draw_case_panel(viewer_state& state);
void draw_input_panel(viewer_state& state);
void draw_report_panel(viewer_state& state);
void draw_inspection_panel(viewer_state& state);
// Leaves this height free beneath the canvas.
void draw_canvas_panel(viewer_state& state, pixel_length height_below);
void draw_step_bar(viewer_state& state);
void draw_view_buttons(viewer_state& state);
void draw_edit_buttons(viewer_state& state);
}
