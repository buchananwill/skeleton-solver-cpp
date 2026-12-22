#include "canvas_input_parts.h"

#include "canvas_lines.h"
#include "shown_result.h"
#include "vector_element.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] emphasis get_edge_emphasis(session const& shown, loop_edge drawn);
[[nodiscard]] emphasis get_vertex_emphasis(session const& shown, loop_vertex drawn);
[[nodiscard]] bool is_selected_edge(session const& shown, loop_edge drawn);
[[nodiscard]] bool is_selected_vertex(session const& shown, loop_vertex drawn);
[[nodiscard]] std::optional<canvas_point> map_input_vertex(solve_input const& input, loop_vertex vertex,
                                                           canvas_view view);
void append_refused_vertex_mark(canvas_drawing& drawing, solve_input const& input, loop_vertex vertex,
                                canvas_view view);
void append_refused_edge_marks(canvas_drawing& drawing, solve_input const& input,
                               skeleton_solver::input_refusal const& refused, canvas_view view);
[[nodiscard]] bool is_refused_edge(skeleton_solver::input_refusal const& refused, loop_edge edge);

std::vector<input_line> make_input_lines(solve_input const& input, canvas_view view)
{
    std::vector<input_line> lines;
    for (std::size_t place = 0; place < input.loops.size(); ++place)
    {
        std::vector<skeleton_solver::vector2> const& vertices = input.loops[place].vertices;
        element_class const drawn_as = place == 0 ? element_class::outline : element_class::hole;
        for (std::size_t at = 0; at < vertices.size(); ++at)
        {
            loop_edge const edge{.loop = skeleton_solver::loop_index{static_cast<int>(place)},
                                 .edge = skeleton_solver::input_edge_index{static_cast<int>(at)}};
            lines.push_back({.edge = edge,
                             .drawn_as = drawn_as,
                             .ends = map_ends(view, {vertices[at], vertices[(at + 1) % vertices.size()]})});
        }
    }
    return lines;
}

std::optional<std::optional<skeleton_solver::node_id>> find_solved_node(session const& shown, loop_vertex vertex)
{
    auto const result = find_shown_result(shown);
    if (!result)
    {
        return std::nullopt;
    }
    auto const map = find_element(result->get().loop_maps, static_cast<std::size_t>(vertex.loop.value));
    auto const mapped =
        map ? find_element(map->get().vertex_to_node, static_cast<std::size_t>(vertex.vertex.value)) : std::nullopt;
    if (!mapped)
    {
        return std::nullopt;
    }
    return mapped->get();
}

std::optional<skeleton_solver::edge_id> find_solved_edge(session const& shown, loop_edge edge)
{
    auto const result = find_shown_result(shown);
    if (!result)
    {
        return std::nullopt;
    }
    auto const map = find_element(result->get().loop_maps, static_cast<std::size_t>(edge.loop.value));
    auto const solved =
        map ? find_element(map->get().edge_to_edge, static_cast<std::size_t>(edge.edge.value)) : std::nullopt;
    if (!solved)
    {
        return std::nullopt;
    }
    return solved->get();
}

void append_input_edges(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    for (input_line const& line : make_input_lines(get_input(shown), view))
    {
        append_line(drawing, {.drawn_as = line.drawn_as, .emphasis = get_edge_emphasis(shown, line.edge)}, line.ends,
                    view.size);
    }
}

void append_input_handles(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    for (input_point const& point : make_input_points(get_input(shown), view))
    {
        append_dot(drawing, {.drawn_as = element_class::vertex, .emphasis = get_vertex_emphasis(shown, point.vertex)},
                   point.at);
    }
}

std::vector<input_point> make_input_points(solve_input const& input, canvas_view view)
{
    std::vector<input_point> points;
    for (std::size_t place = 0; place < input.loops.size(); ++place)
    {
        std::vector<skeleton_solver::vector2> const& vertices = input.loops[place].vertices;
        for (std::size_t at = 0; at < vertices.size(); ++at)
        {
            loop_vertex const vertex{.loop = skeleton_solver::loop_index{static_cast<int>(place)},
                                     .vertex = skeleton_solver::input_vertex_index{static_cast<int>(at)}};
            points.push_back({.vertex = vertex, .at = map_to_canvas(view, vertices[at])});
        }
    }
    return points;
}

// An index with no loop named is the outline's, as node 4's picture marks it.
void append_refusal_marks(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    shown_outcome const outcome = get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<skeleton_solver::input_refusal>(outcome->get()))
    {
        return;
    }
    auto const& refused = std::get<skeleton_solver::input_refusal>(outcome->get());
    bool const is_vertex = refused.index && std::holds_alternative<skeleton_solver::input_vertex_index>(*refused.index);
    if (is_vertex)
    {
        loop_vertex const vertex{.loop = refused.loop.value_or(skeleton_solver::loop_index{0}),
                                 .vertex = std::get<skeleton_solver::input_vertex_index>(*refused.index)};
        append_refused_vertex_mark(drawing, get_input(shown), vertex, view);
        return;
    }
    append_refused_edge_marks(drawing, get_input(shown), refused, view);
}

emphasis get_edge_emphasis(session const& shown, loop_edge drawn)
{
    return is_selected_edge(shown, drawn) ? emphasis::selected : emphasis::none;
}

emphasis get_vertex_emphasis(session const& shown, loop_vertex drawn)
{
    return is_selected_vertex(shown, drawn) ? emphasis::selected : emphasis::none;
}

bool is_selected_edge(session const& shown, loop_edge drawn)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(shown.selected))
    {
        return std::get<skeleton_solver::loop_index>(shown.selected) == drawn.loop;
    }
    if (std::holds_alternative<loop_edge>(shown.selected))
    {
        loop_edge const chosen = std::get<loop_edge>(shown.selected);
        return chosen.loop == drawn.loop && chosen.edge == drawn.edge;
    }
    if (std::holds_alternative<skeleton_solver::edge_id>(shown.selected))
    {
        return find_solved_edge(shown, drawn) == std::get<skeleton_solver::edge_id>(shown.selected);
    }
    return false;
}

// A selected exterior node is shown on its vertex's handle, as it has no dot of its own.
bool is_selected_vertex(session const& shown, loop_vertex drawn)
{
    if (std::holds_alternative<loop_vertex>(shown.selected))
    {
        loop_vertex const chosen = std::get<loop_vertex>(shown.selected);
        return chosen.loop == drawn.loop && chosen.vertex == drawn.vertex;
    }
    if (std::holds_alternative<skeleton_solver::node_id>(shown.selected))
    {
        auto const mapped = find_solved_node(shown, drawn);
        return mapped && *mapped == std::get<skeleton_solver::node_id>(shown.selected);
    }
    return false;
}

std::optional<canvas_point> map_input_vertex(solve_input const& input, loop_vertex vertex, canvas_view view)
{
    std::optional<std::size_t> const loop = find_index(vertex.loop.value, input.loops.size());
    if (!loop)
    {
        return std::nullopt;
    }
    std::optional<std::size_t> const at = find_index(vertex.vertex.value, input.loops[*loop].vertices.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_to_canvas(view, input.loops[*loop].vertices[*at]);
}

void append_refused_vertex_mark(canvas_drawing& drawing, solve_input const& input, loop_vertex vertex, canvas_view view)
{
    append_dot(drawing, {.drawn_as = element_class::mark, .emphasis = emphasis::none},
               map_input_vertex(input, vertex, view));
}

void append_refused_edge_marks(canvas_drawing& drawing, solve_input const& input,
                               skeleton_solver::input_refusal const& refused, canvas_view view)
{
    bool const is_nothing_named = !refused.loop && !refused.index;
    if (is_nothing_named)
    {
        return;
    }
    bool is_found = false;
    for (input_line const& line : make_input_lines(input, view))
    {
        if (is_refused_edge(refused, line.edge))
        {
            is_found = true;
            append_line(drawing, {.drawn_as = element_class::mark, .emphasis = emphasis::none}, line.ends, view.size);
        }
    }
    if (!is_found)
    {
        ++drawing.not_drawn.value;
    }
}

bool is_refused_edge(skeleton_solver::input_refusal const& refused, loop_edge edge)
{
    if (edge.loop != refused.loop.value_or(skeleton_solver::loop_index{0}))
    {
        return false;
    }
    return !refused.index || std::get<skeleton_solver::input_edge_index>(*refused.index) == edge.edge;
}
}
