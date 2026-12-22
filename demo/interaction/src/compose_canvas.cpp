#include "canvas_graph_parts.h"
#include "canvas_input_parts.h"
#include "canvas_labels.h"
#include "shown_result.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] region_ground get_ground(session const& shown);
}

canvas_drawing compose_canvas(session const& shown, canvas_view view, id_labels labels)
{
    canvas_drawing drawing{.ground = detail::get_ground(shown),
                           .fill = fill_even_odd(get_input(shown), view),
                           .strokes = {},
                           .dots = {},
                           .labels = {},
                           .not_drawn = not_drawn_count{0}};
    detail::append_input_edges(drawing, shown, view);
    detail::append_graph_edges(drawing, shown, view);
    detail::append_node_dots(drawing, shown, view);
    detail::append_input_handles(drawing, shown, view);
    detail::append_diagnostic_marks(drawing, shown, view);
    detail::append_refusal_marks(drawing, shown, view);
    if (labels == id_labels::shown)
    {
        detail::append_labels(drawing, shown, view);
    }
    return drawing;
}

namespace detail
{
region_ground get_ground(session const& shown)
{
    auto const stepped = find_shown_stepped(shown);
    std::optional<std::size_t> const snapshot = find_shown_snapshot(shown);
    bool const is_first_failed = stepped && snapshot && stepped->get().first_failed_snapshot == snapshot;
    return is_first_failed ? region_ground::failed : region_ground::plain;
}
}
}
