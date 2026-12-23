#include "canvas_input_parts.h"

#include "canvas_composition.h"
#include "canvas_lines.h"
#include "input_emphasis.h"
#include "input_lines.h"
#include "input_points.h"

#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo::detail
{
void append_input_edges(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected)
{
    for (input_line const& line : composed.input_lines)
    {
        append_line(
            drawing,
            {.drawn_as = line.drawn_as, .emphasis = get_edge_emphasis(composed.current_solve, selected, line.edge)},
            line.ends, composed.view.size);
    }
}

void append_input_handles(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected)
{
    for (input_point const& point : composed.input_points)
    {
        append_dot(drawing,
                   {.drawn_as = element_class::vertex,
                    .emphasis = get_vertex_emphasis(composed.current_solve, selected, point.vertex)},
                   point.at);
    }
}
}
