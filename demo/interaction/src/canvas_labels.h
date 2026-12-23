#pragma once

namespace skeleton_solver_demo
{
struct canvas_drawing;
}

namespace skeleton_solver_demo::detail
{
struct canvas_composition;

// One numbering: the shown result's node and edge ids with an `x` on each vertex the solve removed, or the input's
// vertex indices where no result is current.
void append_labels(canvas_drawing& drawing, canvas_composition const& composed);
// How many elements were left out, in the canvas's top left corner, or nothing where none was (demo 52).
void append_not_drawn_label(canvas_drawing& drawing);
}
