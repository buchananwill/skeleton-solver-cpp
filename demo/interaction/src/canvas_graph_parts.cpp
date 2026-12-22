#include "canvas_graph_parts.h"

#include "canvas_composition.h"
#include "canvas_lines.h"
#include "graph_lines.h"
#include "graph_nodes.h"
#include "selection_emphasis.h"
#include "shown_result.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/selection.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
// Dimmed where the graph is an earlier outcome's, whose ids no selection names.
template <typename Element>
[[nodiscard]] emphasis get_graph_emphasis(canvas_composition const& composed, selection const& selected,
                                          Element element);

void append_graph_edges(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected)
{
    drawing.not_drawn.value += composed.graph_edges.unheld.value;
    for (graph_line const& line : composed.graph_edges.lines)
    {
        append_line(drawing, {.drawn_as = line.drawn_as, .emphasis = get_graph_emphasis(composed, selected, line.edge)},
                    line.ends, composed.view.size);
    }
}

void append_node_dots(canvas_drawing& drawing, canvas_composition const& composed, selection const& selected)
{
    for (graph_node const& node : composed.graph_nodes)
    {
        append_dot(drawing,
                   {.drawn_as = element_class::skeleton, .emphasis = get_graph_emphasis(composed, selected, node.node)},
                   node.at);
    }
}

template <typename Element>
emphasis get_graph_emphasis(canvas_composition const& composed, selection const& selected, Element element)
{
    return composed.is_earlier ? emphasis::dimmed : get_emphasis(selected, element);
}

void append_diagnostic_marks(canvas_drawing& drawing, canvas_composition const& composed)
{
    bool const is_at_result = composed.current_solve && !composed.current_solve->snapshot;
    if (!is_at_result)
    {
        return;
    }
    skeleton_solver::solve_result const& result = composed.current_solve->stepped.get().result;
    element_paint const mark{.drawn_as = element_class::mark, .emphasis = emphasis::none};
    for (skeleton_solver::diagnostic const& reported : result.diagnostics)
    {
        if (!reported.causality)
        {
            continue;
        }
        if (std::holds_alternative<skeleton_solver::node_id>(reported.causality->element_id))
        {
            skeleton_solver::node_id const node = std::get<skeleton_solver::node_id>(reported.causality->element_id);
            append_dot(drawing, mark, map_node(composed.view, result.graph, node));
        }
        else
        {
            skeleton_solver::edge_id const edge = std::get<skeleton_solver::edge_id>(reported.causality->element_id);
            std::optional<std::size_t> const at = find_index(edge.value, result.graph.edges.size());
            append_line(drawing, mark,
                        at ? find_edge_ends(composed.view, result.graph, result.graph.edges[*at]) : std::nullopt,
                        composed.view.size);
        }
    }
}
}
