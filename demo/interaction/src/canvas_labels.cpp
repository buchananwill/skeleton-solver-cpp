#include "canvas_labels.h"

#include "canvas_graph_parts.h"
#include "canvas_input_parts.h"
#include "canvas_lines.h"
#include "shown_result.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_demo::detail
{
// A node's or a vertex's id sits this far right of it and as far above.
inline constexpr double label_offset = 6;

void append_index_labels(canvas_drawing& drawing, solve_input const& input, canvas_view view);
void append_vertex_ids(canvas_drawing& drawing, session const& shown, canvas_view view);
void append_vertex_id(canvas_drawing& drawing, session const& shown, loop_vertex vertex, canvas_point at);
void append_node_ids(canvas_drawing& drawing, session const& shown, canvas_view view);
void append_exterior_edge_ids(canvas_drawing& drawing, session const& shown, canvas_view view);
void append_interior_edge_ids(canvas_drawing& drawing, session const& shown, canvas_view view);
void append_id_beside(canvas_drawing& drawing, canvas_point element, std::string text);
[[nodiscard]] std::string make_index_text(loop_vertex vertex);
[[nodiscard]] std::string make_edge_text(skeleton_solver::edge_id edge);

void append_labels(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    if (!find_shown_result(shown))
    {
        append_index_labels(drawing, get_input(shown), view);
        return;
    }
    append_vertex_ids(drawing, shown, view);
    append_node_ids(drawing, shown, view);
    append_exterior_edge_ids(drawing, shown, view);
    append_interior_edge_ids(drawing, shown, view);
}

void append_index_labels(canvas_drawing& drawing, solve_input const& input, canvas_view view)
{
    for (input_point const& point : make_input_points(input, view))
    {
        if (point.at)
        {
            append_id_beside(drawing, *point.at, make_index_text(point.vertex));
        }
    }
}

std::string make_index_text(loop_vertex vertex)
{
    std::string const prefix = vertex.loop.value == 0 ? "v" : std::to_string(vertex.loop.value) + ":v";
    return prefix + std::to_string(vertex.vertex.value);
}

void append_vertex_ids(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    for (input_point const& point : make_input_points(get_input(shown), view))
    {
        if (point.at)
        {
            append_vertex_id(drawing, shown, point.vertex, *point.at);
        }
    }
}

// An input vertex takes its exterior node's id, and only that: an id that names no exterior node of the shown graph
// gives no label.
void append_vertex_id(canvas_drawing& drawing, session const& shown, loop_vertex vertex, canvas_point at)
{
    auto const mapped = find_solved_node(shown, vertex);
    auto const graph = get_shown_graph(shown);
    if (!mapped || !graph)
    {
        return;
    }
    if (!*mapped)
    {
        drawing.labels.push_back({.at = at, .kind = label_kind::removed, .text = "x"});
        return;
    }
    skeleton_solver::node_id const node = **mapped;
    std::size_t const exterior = get_exterior_count(graph->get().num_exterior_nodes, graph->get().nodes.size());
    if (find_index(node.value, exterior))
    {
        append_id_beside(drawing, at, "n" + std::to_string(node.value));
    }
}

void append_node_ids(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    auto const graph = get_shown_graph(shown);
    if (!graph)
    {
        return;
    }
    std::size_t const count = graph->get().nodes.size();
    for (std::size_t at = get_exterior_count(graph->get().num_exterior_nodes, count); at < count; ++at)
    {
        std::optional<canvas_point> const point = map_to_canvas(view, graph->get().nodes[at].position);
        if (point)
        {
            append_id_beside(drawing, *point, "n" + std::to_string(at));
        }
    }
}

// Input edges that a removed vertex joined into one solved edge give its id once, on the first of them that is drawn.
void append_exterior_edge_ids(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    auto const graph = get_shown_graph(shown);
    if (!graph)
    {
        return;
    }
    std::vector<bool> is_labelled(get_exterior_count(graph->get().num_exterior_nodes, graph->get().edges.size()));
    for (input_line const& line : make_input_lines(get_input(shown), view))
    {
        std::optional<skeleton_solver::edge_id> const solved = find_solved_edge(shown, line.edge);
        std::optional<std::size_t> const at = solved ? find_index(solved->value, is_labelled.size()) : std::nullopt;
        if (!solved || !at || is_labelled[*at])
        {
            continue;
        }
        std::optional<canvas_point> const middle = find_line_middle(line.ends, view.size);
        if (middle)
        {
            is_labelled[*at] = true;
            drawing.labels.push_back({.at = *middle, .kind = label_kind::id, .text = make_edge_text(*solved)});
        }
    }
}

void append_interior_edge_ids(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    for (graph_line const& line : make_graph_lines(shown, view))
    {
        std::optional<canvas_point> const middle = find_line_middle(line.ends, view.size);
        if (middle)
        {
            drawing.labels.push_back({.at = *middle, .kind = label_kind::id, .text = make_edge_text(line.edge)});
        }
    }
}

void append_id_beside(canvas_drawing& drawing, canvas_point element, std::string text)
{
    drawing.labels.push_back({.at = {.x = element.x + label_offset, .y = element.y - label_offset},
                              .kind = label_kind::id,
                              .text = std::move(text)});
}

std::string make_edge_text(skeleton_solver::edge_id edge)
{
    return "e" + std::to_string(edge.value);
}
}
