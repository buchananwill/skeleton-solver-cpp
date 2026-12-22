#include "canvas_input_parts.h"

#include "canvas_composition.h"
#include "canvas_lines.h"
#include "input_lines.h"
#include "input_points.h"
#include "selection_emphasis.h"
#include "shown_result.h"
#include "solved_elements.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] emphasis get_edge_emphasis(canvas_composition const& composed, selection const& selected,
                                         loop_edge drawn);
[[nodiscard]] emphasis get_vertex_emphasis(canvas_composition const& composed, selection const& selected,
                                           loop_vertex drawn);

void append_input_edges(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected)
{
    for (input_line const& line : composed.input_lines)
    {
        append_line(drawing, {.drawn_as = line.drawn_as, .emphasis = get_edge_emphasis(composed, selected, line.edge)},
                    line.ends, composed.view.size);
    }
}

void append_input_handles(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected)
{
    for (input_point const& point : composed.input_points)
    {
        append_dot(
            drawing,
            {.drawn_as = element_class::vertex, .emphasis = get_vertex_emphasis(composed, selected, point.vertex)},
            point.at);
    }
}

emphasis get_edge_emphasis(canvas_composition const& composed, selection const& selected, loop_edge drawn)
{
    std::optional<skeleton_solver::edge_id> const solved =
        composed.solve ? find_solved_edge(composed.solve->stepped.get().result, drawn) : std::nullopt;
    return get_emphasis(selected, drawn.loop, drawn, solved);
}

// A selected exterior node is shown on its vertex's handle, as it has no dot of its own.
emphasis get_vertex_emphasis(canvas_composition const& composed, selection const& selected, loop_vertex drawn)
{
    std::optional<solved_vertex> const solved =
        composed.solve ? find_solved_vertex(composed.solve->stepped.get().result, drawn) : std::nullopt;
    return get_emphasis(selected, drawn, solved ? solved->node : std::nullopt);
}
}
