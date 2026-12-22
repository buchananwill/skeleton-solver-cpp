#include "canvas_refusal_marks.h"

#include "canvas_composition.h"
#include "canvas_lines.h"
#include "find_shown.h"
#include "input_lines.h"
#include "input_points.h"
#include "shown_result.h"

#include <skeleton_solver/input_refusal.h>

#include <algorithm>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
void append_refused_vertex_mark(canvas_drawing& drawing, canvas_composition const& composed, loop_vertex refused);
// Marks the edge named, or every edge of the loop where none is.
void append_refused_edge_marks(canvas_drawing& drawing, canvas_composition const& composed,
                               skeleton_solver::loop_index loop, std::optional<skeleton_solver::input_edge_index> edge);

inline constexpr element_paint refusal_mark{.drawn_as = element_class::mark, .emphasis = emphasis::none};

// An index with no loop named is the outline's, as node 4's picture marks it.
void append_refusal_marks(canvas_drawing& drawing, canvas_composition const& composed, session const& shown)
{
    std::optional<std::reference_wrapper<skeleton_solver::input_refusal const>> const found =
        find_shown<skeleton_solver::input_refusal>(shown);
    if (!found)
    {
        return;
    }
    skeleton_solver::input_refusal const& refused = found->get();
    bool const is_nothing_named = !refused.loop && !refused.index;
    if (is_nothing_named)
    {
        return;
    }
    skeleton_solver::loop_index const loop = refused.loop.value_or(skeleton_solver::loop_index{0});
    bool const is_vertex = refused.index && std::holds_alternative<skeleton_solver::input_vertex_index>(*refused.index);
    if (is_vertex)
    {
        append_refused_vertex_mark(
            drawing, composed, {.loop = loop, .vertex = std::get<skeleton_solver::input_vertex_index>(*refused.index)});
        return;
    }
    std::optional<skeleton_solver::input_edge_index> const edge =
        refused.index ? std::optional{std::get<skeleton_solver::input_edge_index>(*refused.index)} : std::nullopt;
    append_refused_edge_marks(drawing, composed, loop, edge);
}

void append_refused_vertex_mark(canvas_drawing& drawing, canvas_composition const& composed, loop_vertex refused)
{
    auto const found = std::ranges::find_if(composed.input_points,
                                            [refused](input_point const& point) { return point.vertex == refused; });
    append_dot(drawing, refusal_mark, found == composed.input_points.end() ? std::nullopt : found->at);
}

void append_refused_edge_marks(canvas_drawing& drawing, canvas_composition const& composed,
                               skeleton_solver::loop_index loop, std::optional<skeleton_solver::input_edge_index> edge)
{
    bool is_found = false;
    for (input_line const& line : composed.input_lines)
    {
        bool const is_refused = line.edge.loop == loop && (!edge || line.edge.edge == *edge);
        if (is_refused)
        {
            is_found = true;
            append_line(drawing, refusal_mark, line.ends, composed.view.size);
        }
    }
    if (!is_found)
    {
        ++drawing.not_drawn.value;
    }
}
}
