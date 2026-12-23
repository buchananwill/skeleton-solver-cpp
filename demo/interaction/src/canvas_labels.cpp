#include "canvas_labels.h"

#include "canvas_composition.h"
#include "canvas_lines.h"
#include "graph_lines.h"
#include "graph_nodes.h"
#include "input_lines.h"
#include "input_points.h"
#include "shown_result.h"
#include "solved_elements.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/selection.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_demo::detail
{
inline constexpr double id_offset_right_and_up = 6;
inline constexpr double count_inset = 6; // from the canvas's left and top

void append_index_labels(canvas_drawing& drawing, canvas_composition const& composed);
void append_vertex_labels(canvas_drawing& drawing, canvas_composition const& composed, shown_solve solve);
void append_exterior_node_id(canvas_drawing& drawing, skeleton_solver::graph const& graph,
                             skeleton_solver::node_id node, canvas_point at);
void append_node_ids(canvas_drawing& drawing, canvas_composition const& composed);
void append_exterior_edge_ids(canvas_drawing& drawing, canvas_composition const& composed, shown_solve solve);
void append_interior_edge_ids(canvas_drawing& drawing, canvas_composition const& composed);
void append_id_beside(canvas_drawing& drawing, canvas_point element, std::string text);
[[nodiscard]] std::string make_index_text(loop_vertex vertex);
[[nodiscard]] std::string make_node_id_text(skeleton_solver::node_id node);
[[nodiscard]] std::string make_edge_id_text(skeleton_solver::edge_id edge);

void append_labels(canvas_drawing& drawing, canvas_composition const& composed)
{
    if (!composed.current_solve)
    {
        append_index_labels(drawing, composed);
        return;
    }
    append_vertex_labels(drawing, composed, *composed.current_solve);
    append_node_ids(drawing, composed);
    append_exterior_edge_ids(drawing, composed, *composed.current_solve);
    append_interior_edge_ids(drawing, composed);
}

void append_not_drawn_label(canvas_drawing& drawing)
{
    if (drawing.not_drawn.value > 0)
    {
        drawing.labels.push_back({.at = {.x = count_inset, .y = count_inset + label_font_size.value},
                                  .kind = label_kind::not_drawn,
                                  .text = "not drawn " + std::to_string(drawing.not_drawn.value)});
    }
}

void append_index_labels(canvas_drawing& drawing, canvas_composition const& composed)
{
    for (input_point const& point : composed.input_points)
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

void append_vertex_labels(canvas_drawing& drawing, canvas_composition const& composed, shown_solve solve)
{
    for (input_point const& point : composed.input_points)
    {
        std::optional<solved_vertex> const solved = find_solved_vertex(solve.stepped.get().result, point.vertex);
        bool const is_labellable = point.at && solved;
        if (!is_labellable)
        {
            continue;
        }
        if (solved->node)
        {
            append_exterior_node_id(drawing, get_graph(solve), *solved->node, *point.at);
        }
        else
        {
            drawing.labels.push_back({.at = *point.at, .kind = label_kind::removed, .text = "x"});
        }
    }
}

void append_exterior_node_id(canvas_drawing& drawing, skeleton_solver::graph const& graph,
                             skeleton_solver::node_id node, canvas_point at)
{
    if (find_index(node.value, static_cast<std::size_t>(get_exterior_node_count(graph))))
    {
        append_id_beside(drawing, at, make_node_id_text(node));
    }
}

void append_node_ids(canvas_drawing& drawing, canvas_composition const& composed)
{
    for (graph_node const& node : composed.graph_nodes)
    {
        if (node.at)
        {
            append_id_beside(drawing, *node.at, make_node_id_text(node.node));
        }
    }
}

// Input edges that a removed vertex joined into one solved edge give its id once, on the first of them that is drawn.
void append_exterior_edge_ids(canvas_drawing& drawing, canvas_composition const& composed, shown_solve solve)
{
    std::vector<bool> is_labelled(static_cast<std::size_t>(get_exterior_edge_count(get_graph(solve))));
    for (input_line const& line : composed.input_lines)
    {
        std::optional<skeleton_solver::edge_id> const solved = find_solved_edge(solve.stepped.get().result, line.edge);
        std::optional<std::size_t> const at = solved ? find_index(solved->value, is_labelled.size()) : std::nullopt;
        bool const is_first_of_its_edge = solved && at && !is_labelled[*at];
        if (!is_first_of_its_edge)
        {
            continue;
        }
        std::optional<canvas_point> const middle = find_line_middle(line.ends, composed.view.size);
        if (middle)
        {
            is_labelled[*at] = true;
            drawing.labels.push_back({.at = *middle, .kind = label_kind::id, .text = make_edge_id_text(*solved)});
        }
    }
}

void append_interior_edge_ids(canvas_drawing& drawing, canvas_composition const& composed)
{
    for (graph_line const& line : composed.graph_edges.lines)
    {
        std::optional<canvas_point> const middle = find_line_middle(line.ends, composed.view.size);
        if (middle)
        {
            drawing.labels.push_back({.at = *middle, .kind = label_kind::id, .text = make_edge_id_text(line.edge)});
        }
    }
}

void append_id_beside(canvas_drawing& drawing, canvas_point element, std::string text)
{
    drawing.labels.push_back({.at = {.x = element.x + id_offset_right_and_up, .y = element.y - id_offset_right_and_up},
                              .kind = label_kind::id,
                              .text = std::move(text)});
}

std::string make_node_id_text(skeleton_solver::node_id node)
{
    return "n" + std::to_string(node.value);
}

std::string make_edge_id_text(skeleton_solver::edge_id edge)
{
    return "e" + std::to_string(edge.value);
}
}
