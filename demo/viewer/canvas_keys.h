#pragma once

#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_demo::detail
{
// The canvas's item is the one last submitted.
void handle_canvas_keys(viewer_state& state, canvas_point pointer);
}
