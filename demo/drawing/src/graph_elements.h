#pragma once

#include <skeleton_solver/graph.h>

#include <skeleton_solver_demo/edge_class.h>

namespace skeleton_solver
{
struct solve_result;
}

namespace skeleton_solver_demo::detail
{
struct panel_canvas;

void draw_interior_edges(panel_canvas& canvas, skeleton_solver::graph const& graph, previous_edges before);
void draw_diagnostic_marks(panel_canvas& canvas, skeleton_solver::solve_result const& result);
}
