#pragma once

#include "element_class.h"
#include "panel_canvas.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver_demo::detail
{
using input_loops = std::vector<std::vector<skeleton_solver::vector2>>;

struct panel_history // what tells a step's panel from the result's
{
    element_class stub{};                                         // the class of a live edge without a target
    std::optional<std::span<skeleton_solver::edge const>> before; // the edges of the step before, from step 1
};

// The filled region, then an edge of each loop from each vertex to the next.
void draw_input_edges(panel_canvas& canvas, input_loops const& loops);
void draw_interior_edges(panel_canvas& canvas, skeleton_solver::graph const& graph, panel_history const& history);
void draw_input_vertices(panel_canvas& canvas, input_loops const& loops);
void draw_diagnostic_marks(panel_canvas& canvas, skeleton_solver::solve_result const& result);
void draw_refusal_mark(panel_canvas& canvas, input_loops const& loops, skeleton_solver::input_refusal const& refusal);
}
