#pragma once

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
}
