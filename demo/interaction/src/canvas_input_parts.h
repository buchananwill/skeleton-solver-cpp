#pragma once

#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo
{
struct canvas_drawing;
}

namespace skeleton_solver_demo::detail
{
struct canvas_composition;

void append_input_edges(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected);
void append_input_handles(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected);
}
