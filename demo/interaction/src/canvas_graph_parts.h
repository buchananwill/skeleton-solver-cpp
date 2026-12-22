#pragma once

#include "canvas_lines.h"

#include <skeleton_solver/element_ids.h>

#include <cstddef>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <vector>

namespace skeleton_solver_demo
{
struct session;
enum class element_class;
}

namespace skeleton_solver_demo::detail
{
struct graph_line
{
    skeleton_solver::edge_id edge{};
    element_class drawn_as{};
    canvas_ends ends;
};

// The interior edges that the shown graph draws, a stub standing for one without a target.
[[nodiscard]] std::vector<graph_line> make_graph_lines(session const& shown, canvas_view view);
// How many of the ids from 0 are exterior elements, of the `held` elements a graph has and the count it declares.
[[nodiscard]] std::size_t get_exterior_count(int declared, std::size_t held);
void append_graph_edges(canvas_drawing& drawing, session const& shown, canvas_view view);
void append_node_dots(canvas_drawing& drawing, session const& shown, canvas_view view);
// At the result alone.
void append_diagnostic_marks(canvas_drawing& drawing, session const& shown, canvas_view view);
}
