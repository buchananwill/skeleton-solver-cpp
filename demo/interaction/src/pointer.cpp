#include "graph_lines.h"
#include "graph_nodes.h"
#include "input_lines.h"
#include "pointer_reach.h"
#include "segment_foot.h"
#include "shown_result.h"

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_demo
{
namespace detail
{
void offer_nodes(nearest_pick& best, shown_solve solve, canvas_view view, canvas_point pointer);
void offer_input_edges(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer);
void offer_graph_edges(nearest_pick& best, shown_solve solve, canvas_view view, canvas_point pointer);
}

selection pick_element(session const& shown, canvas_view view, canvas_point pointer)
{
    solve_input const& input = get_input(shown);
    std::optional<detail::shown_solve> const solve = detail::find_current_solve(shown);
    detail::nearest_pick point;
    detail::offer_input_vertices(point, input, view, pointer);
    if (solve)
    {
        detail::offer_nodes(point, *solve, view, pointer);
    }
    if (detail::has_chosen(point))
    {
        return point.chosen;
    }
    detail::nearest_pick segment;
    detail::offer_input_edges(segment, input, view, pointer);
    if (solve)
    {
        detail::offer_graph_edges(segment, *solve, view, pointer);
    }
    return segment.chosen;
}

namespace detail
{
void offer_nodes(nearest_pick& best, shown_solve solve, canvas_view view, canvas_point pointer)
{
    for (graph_node const& node : make_graph_nodes(get_graph(solve), view))
    {
        if (node.at)
        {
            offer_element(best, node.node, get_squared_distance({*node.at, pointer}));
        }
    }
}

void offer_input_edges(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer)
{
    for (input_line const& line : make_input_lines(input, view))
    {
        std::optional<segment_foot> const foot = line.ends ? find_foot(*line.ends, view.size, pointer) : std::nullopt;
        if (foot)
        {
            offer_element(best, line.edge, foot->away);
        }
    }
}

// The lines are the ones the canvas draws, which hold no exterior edge: that lies on its input edge, picked there.
void offer_graph_edges(nearest_pick& best, shown_solve solve, canvas_view view, canvas_point pointer)
{
    for (graph_line const& line : make_graph_lines(solve, view).lines)
    {
        std::optional<segment_foot> const foot = line.ends ? find_foot(*line.ends, view.size, pointer) : std::nullopt;
        if (foot)
        {
            offer_element(best, line.edge, foot->away);
        }
    }
}
}
}
