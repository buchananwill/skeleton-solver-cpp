#pragma once

#include "viewer_layout.h"
#include "viewer_state.h"

#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo
{
struct canvas_drawing;
}

namespace skeleton_solver_demo::detail
{
void paint_canvas(canvas_drawing const& drawing, screen_origin origin, canvas_size size, display_scale scale);
}
