#pragma once

#include <skeleton_solver/graph.h>

#include <optional>
#include <span>

namespace skeleton_solver
{
struct solve_result;
}

namespace skeleton_solver_demo::detail
{
struct panel_canvas;

// The edges of the step before, from step 1.
using previous_edges = std::optional<std::span<skeleton_solver::edge const>>;

void draw_interior_edges(panel_canvas& canvas, skeleton_solver::graph const& graph, previous_edges before);
void draw_diagnostic_marks(panel_canvas& canvas, skeleton_solver::solve_result const& result);
}
