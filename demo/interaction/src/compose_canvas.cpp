#include "canvas_composition.h"
#include "canvas_graph_parts.h"
#include "canvas_input_parts.h"
#include "canvas_labels.h"
#include "canvas_refusal_marks.h"
#include "graph_lines.h"
#include "graph_nodes.h"
#include "input_lines.h"
#include "input_points.h"
#include "shown_result.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/session.h>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] canvas_composition make_composition(session const& shown, canvas_view view);
[[nodiscard]] region_ground get_ground(std::optional<shown_solve> solve);
}

canvas_drawing compose_canvas(session const& shown, canvas_view view, id_labels labels)
{
    detail::canvas_composition const composed = detail::make_composition(shown, view);
    canvas_drawing drawing{.ground = detail::get_ground(composed.current_solve),
                           .fill = fill_even_odd(get_input(shown), view),
                           .strokes = {},
                           .dots = {},
                           .labels = {},
                           .not_drawn = not_drawn_count{0}};
    detail::append_input_edges(drawing, composed, shown.selected);
    detail::append_graph_edges(drawing, composed, shown.selected);
    detail::append_node_dots(drawing, composed, shown.selected);
    detail::append_input_handles(drawing, composed, shown.selected);
    detail::append_diagnostic_marks(drawing, composed);
    detail::append_refusal_marks(drawing, composed, shown);
    if (labels == id_labels::shown)
    {
        detail::append_labels(drawing, composed);
    }
    detail::append_not_drawn_label(drawing);
    return drawing;
}

namespace detail
{
canvas_composition make_composition(session const& shown, canvas_view view)
{
    std::optional<shown_solve> const skeleton = find_shown_solve(shown);
    std::optional<shown_solve> const current = find_current_solve(shown);
    return {.view = view,
            .current_solve = current,
            .is_earlier = skeleton.has_value() && !current.has_value(),
            .input_lines = make_input_lines(get_input(shown), view),
            .input_points = make_input_points(get_input(shown), view),
            .graph_edges = skeleton ? make_graph_lines(*skeleton, view) : drawn_edges{},
            .graph_nodes = skeleton ? make_graph_nodes(get_graph(*skeleton), view) : std::vector<graph_node>{}};
}

region_ground get_ground(std::optional<shown_solve> solve)
{
    bool const is_first_failed =
        solve && solve->snapshot && solve->stepped.get().first_failed_snapshot == solve->snapshot;
    return is_first_failed ? region_ground::failed : region_ground::plain;
}
}
}
