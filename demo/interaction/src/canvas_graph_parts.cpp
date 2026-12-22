#include "canvas_graph_parts.h"

#include "canvas_lines.h"
#include "shown_result.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edge_class.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/session.h>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
inline constexpr double stub_points = 24;

[[nodiscard]] previous_edges find_previous_edges(session const& shown);
[[nodiscard]] std::optional<canvas_point> map_node(skeleton_solver::graph const& graph, skeleton_solver::node_id node,
                                                   canvas_view view);
[[nodiscard]] canvas_ends find_edge_ends(skeleton_solver::graph const& graph, skeleton_solver::edge_id edge,
                                         canvas_view view);
[[nodiscard]] canvas_segment make_stub(canvas_point source, skeleton_solver::vector2 basis);

std::vector<graph_line> make_graph_lines(session const& shown, canvas_view view)
{
    auto const graph = get_shown_graph(shown);
    if (!graph)
    {
        return {};
    }
    previous_edges const before = find_previous_edges(shown);
    shown_moment const moment = find_shown_snapshot(shown) ? shown_moment::step : shown_moment::result;
    std::vector<graph_line> lines;
    for (skeleton_solver::interior_edge const& interior : graph->get().interior_edges)
    {
        std::optional<std::size_t> const at = find_index(interior.edge_id.value, graph->get().edges.size());
        if (!at)
        {
            lines.push_back({.edge = interior.edge_id, .drawn_as = element_class::skeleton, .ends = std::nullopt});
            continue;
        }
        std::optional<element_class> const drawn_as =
            classify_interior_edge(graph->get().edges[*at], interior, before, moment);
        if (drawn_as)
        {
            lines.push_back({.edge = interior.edge_id,
                             .drawn_as = *drawn_as,
                             .ends = find_edge_ends(graph->get(), interior.edge_id, view)});
        }
    }
    return lines;
}

std::size_t get_exterior_count(int declared, std::size_t held)
{
    return (std::min)(static_cast<std::size_t>((std::max)(declared, 0)), held);
}

void append_graph_edges(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    for (graph_line const& line : make_graph_lines(shown, view))
    {
        bool const is_selected = std::holds_alternative<skeleton_solver::edge_id>(shown.selected)
                                 && std::get<skeleton_solver::edge_id>(shown.selected) == line.edge;
        emphasis const drawn_with = is_selected ? emphasis::selected : emphasis::none;
        append_line(drawing, {.drawn_as = line.drawn_as, .emphasis = drawn_with}, line.ends, view.size);
    }
}

void append_node_dots(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    auto const graph = get_shown_graph(shown);
    if (!graph)
    {
        return;
    }
    std::size_t const count = graph->get().nodes.size();
    for (std::size_t at = get_exterior_count(graph->get().num_exterior_nodes, count); at < count; ++at)
    {
        skeleton_solver::node_id const node{static_cast<int>(at)};
        bool const is_selected = std::holds_alternative<skeleton_solver::node_id>(shown.selected)
                                 && std::get<skeleton_solver::node_id>(shown.selected) == node;
        emphasis const drawn_with = is_selected ? emphasis::selected : emphasis::none;
        append_dot(drawing, {.drawn_as = element_class::skeleton, .emphasis = drawn_with},
                   map_node(graph->get(), node, view));
    }
}

void append_diagnostic_marks(canvas_drawing& drawing, session const& shown, canvas_view view)
{
    auto const result = find_shown_result(shown);
    auto const graph = get_shown_graph(shown);
    bool const is_at_result = result && graph && !find_shown_snapshot(shown);
    if (!is_at_result)
    {
        return;
    }
    element_paint const mark{.drawn_as = element_class::mark, .emphasis = emphasis::none};
    for (skeleton_solver::diagnostic const& reported : result->get().diagnostics)
    {
        if (!reported.causality)
        {
            continue;
        }
        if (std::holds_alternative<skeleton_solver::node_id>(reported.causality->element_id))
        {
            auto const node = std::get<skeleton_solver::node_id>(reported.causality->element_id);
            append_dot(drawing, mark, map_node(graph->get(), node, view));
        }
        else
        {
            auto const edge = std::get<skeleton_solver::edge_id>(reported.causality->element_id);
            append_line(drawing, mark, find_edge_ends(graph->get(), edge, view), view.size);
        }
    }
}

previous_edges find_previous_edges(session const& shown)
{
    auto const stepped = find_shown_stepped(shown);
    std::optional<std::size_t> const snapshot = find_shown_snapshot(shown);
    if (!stepped || !snapshot || *snapshot == 0)
    {
        return std::nullopt;
    }
    return std::span{stepped->get().snapshots[*snapshot - 1].edges};
}

std::optional<canvas_point> map_node(skeleton_solver::graph const& graph, skeleton_solver::node_id node,
                                     canvas_view view)
{
    std::optional<std::size_t> const at = find_index(node.value, graph.nodes.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_to_canvas(view, graph.nodes[*at].position);
}

canvas_ends find_edge_ends(skeleton_solver::graph const& graph, skeleton_solver::edge_id edge, canvas_view view)
{
    std::optional<std::size_t> const at = find_index(edge.value, graph.edges.size());
    if (!at)
    {
        return std::nullopt;
    }
    skeleton_solver::edge const& held = graph.edges[*at];
    std::optional<canvas_point> const source = map_node(graph, held.source, view);
    if (!source)
    {
        return std::nullopt;
    }
    if (!held.target)
    {
        return make_stub(*source, held.basis);
    }
    std::optional<canvas_point> const target = map_node(graph, *held.target, view);
    if (!target)
    {
        return std::nullopt;
    }
    return canvas_segment{*source, *target};
}

// A basis that gives no direction leaves the stub without length, which is drawn as a dot. std::fma fixes the one
// rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
canvas_segment make_stub(canvas_point source, skeleton_solver::vector2 basis)
{
    bool const has_direction = std::isfinite(basis.x) && std::isfinite(basis.y) && std::abs(basis.x) <= farthest_basis
                               && std::abs(basis.y) <= farthest_basis;
    if (!has_direction)
    {
        return {source, source};
    }
    return {source, {.x = std::fma(basis.x, stub_points, source.x), .y = std::fma(-basis.y, stub_points, source.y)}};
}
}
