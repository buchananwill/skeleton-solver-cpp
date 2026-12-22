#pragma once

#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
// One numbering: the shown result's node and edge ids with an `x` on each vertex the solve removed, or the input's
// vertex indices where no result is current.
void append_labels(canvas_drawing& drawing, session const& shown, canvas_view view);
}
