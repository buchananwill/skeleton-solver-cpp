#pragma once

namespace skeleton_solver_demo
{
struct canvas_drawing;
struct session;
}

namespace skeleton_solver_demo::detail
{
struct canvas_composition;

// Marks a shown refusal's vertex or edge, else every edge of the loop it names.
void append_refusal_marks(canvas_drawing& drawing, canvas_composition const& composed, session const& shown);
}
