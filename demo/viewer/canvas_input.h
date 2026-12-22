#pragma once

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_demo::detail
{
// The pointer's and the keys' work on the canvas, whose item is the one last submitted.
void handle_canvas_input(viewer_state& state);
}
