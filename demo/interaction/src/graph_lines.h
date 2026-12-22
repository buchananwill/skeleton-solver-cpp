#pragma once

#include <skeleton_solver/element_ids.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <vector>

namespace skeleton_solver
{
struct edge;
struct graph;
}

namespace skeleton_solver_demo
{
enum class element_class;
}

namespace skeleton_solver_demo::detail
{
struct shown_solve;

struct graph_line
{
    skeleton_solver::edge_id edge{};
    element_class drawn_as{};
    std::optional<canvas_segment> ends; // nothing where an end cannot be mapped
};

struct drawn_edges
{
    std::vector<graph_line> lines;
    not_drawn_count unheld; // the interior edges whose id the graph does not hold
};

// The interior edges that the shown graph draws, a stub standing for one without a target.
[[nodiscard]] drawn_edges make_graph_lines(shown_solve solve, canvas_view view);
// Where the canvas draws this edge of the graph, nothing where an end cannot be mapped.
[[nodiscard]] std::optional<canvas_segment> find_edge_ends(canvas_view view, skeleton_solver::graph const& graph,
                                                           skeleton_solver::edge edge);
}
