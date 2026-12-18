#pragma once

#include <skeleton_solver/vector2.h>

#include <vector>

namespace skeleton_solver
{
struct input_refusal;
}

namespace skeleton_solver_demo::detail
{
struct panel_canvas;

using input_loops = std::vector<std::vector<skeleton_solver::vector2>>;

// The filled region, then an edge of each loop from each vertex to the next.
void draw_input_edges(panel_canvas& canvas, input_loops const& loops);
void draw_input_vertices(panel_canvas& canvas, input_loops const& loops);
void draw_refusal_mark(panel_canvas& canvas, input_loops const& loops, skeleton_solver::input_refusal const& refusal);
}
