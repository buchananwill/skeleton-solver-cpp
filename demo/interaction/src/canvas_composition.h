#pragma once

#include "graph_lines.h"
#include "graph_nodes.h"
#include "input_lines.h"
#include "input_points.h"
#include "shown_result.h"

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <vector>

namespace skeleton_solver_demo::detail
{
// What one composition draws from, resolved once: the shown position and every element's place on the canvas.
struct canvas_composition
{
    canvas_view view;
    std::optional<shown_solve> solve; // the current one, nothing while solving
    bool is_earlier{};                // the graph's parts below are an earlier outcome's, drawn dimmed
    std::vector<input_line> input_lines;
    std::vector<input_point> input_points;
    drawn_edges graph_edges;
    std::vector<graph_node> graph_nodes;
};
}
