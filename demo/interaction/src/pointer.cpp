#include "edge_ends.h"
#include "loop_site.h"
#include "pointer_reach.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edge_class.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>

namespace skeleton_solver_demo
{
namespace detail
{
inline constexpr double stub_points = 24; // of an edge without a target, along its basis

void offer_nodes(nearest_pick& best, skeleton_solver::graph const& graph, canvas_view view, canvas_point pointer);
void offer_input_edges(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer);
void offer_graph_edges(nearest_pick& best, skeleton_solver::graph const& graph, canvas_view view, canvas_point pointer);
[[nodiscard]] std::optional<canvas_point> map_graph_node(skeleton_solver::graph const& graph, canvas_view view,
                                                         skeleton_solver::node_id id);
// Where the canvas draws an interior edge, nothing where it draws none.
[[nodiscard]] std::optional<canvas_segment> map_drawn_edge(skeleton_solver::graph const& graph, canvas_view view,
                                                           skeleton_solver::interior_edge record);
[[nodiscard]] canvas_point get_stub_end(canvas_point source, skeleton_solver::vector2 basis);
}

selection pick_element(session const& shown, canvas_view view, canvas_point pointer)
{
    solve_input const& input = get_input(shown);
    std::optional<std::reference_wrapper<skeleton_solver::graph const>> const graph = get_shown_graph(shown);
    detail::nearest_pick point;
    detail::offer_input_vertices(point, input, view, pointer);
    if (graph)
    {
        detail::offer_nodes(point, graph->get(), view, pointer);
    }
    if (!std::holds_alternative<std::monostate>(point.chosen))
    {
        return point.chosen;
    }
    detail::nearest_pick segment;
    detail::offer_input_edges(segment, input, view, pointer);
    if (graph)
    {
        detail::offer_graph_edges(segment, graph->get(), view, pointer);
    }
    return segment.chosen;
}

namespace detail
{
// An exterior node has no dot of its own: what is there to pick is its input vertex.
void offer_nodes(nearest_pick& best, skeleton_solver::graph const& graph, canvas_view view, canvas_point pointer)
{
    auto const first = static_cast<std::size_t>((std::max)(graph.num_exterior_nodes, 0));
    for (std::size_t at = first; at < graph.nodes.size(); ++at)
    {
        std::optional<canvas_point> const point = map_to_canvas(view, graph.nodes[at].position);
        if (point)
        {
            offer_element(best, skeleton_solver::node_id{static_cast<int>(at)},
                          get_squared_distance({*point, pointer}));
        }
    }
}

void offer_input_edges(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer)
{
    for (loop_site const& site : list_sites(input))
    {
        caller_segment const ends = get_edge_ends(input.loops[site.loop.value].vertices, site.element.value);
        std::optional<canvas_point> const from = map_to_canvas(view, ends[0]);
        std::optional<canvas_point> const to = map_to_canvas(view, ends[1]);
        if (from && to)
        {
            offer_element(best,
                          loop_edge{.loop = skeleton_solver::loop_index{static_cast<int>(site.loop.value)},
                                    .edge = skeleton_solver::input_edge_index{static_cast<int>(site.element.value)}},
                          find_foot({*from, *to}, pointer).away);
        }
    }
}

// The interior edges alone: an exterior edge lies on its input edge, which is what is picked there.
void offer_graph_edges(nearest_pick& best, skeleton_solver::graph const& graph, canvas_view view, canvas_point pointer)
{
    for (skeleton_solver::interior_edge const& record : graph.interior_edges)
    {
        std::optional<canvas_segment> const drawn = map_drawn_edge(graph, view, record);
        if (drawn)
        {
            offer_element(best, record.edge_id, find_foot(*drawn, pointer).away);
        }
    }
}

std::optional<canvas_point> map_graph_node(skeleton_solver::graph const& graph, canvas_view view,
                                           skeleton_solver::node_id id)
{
    std::optional<std::size_t> const at = find_index(id.value, graph.nodes.size());
    return at ? map_to_canvas(view, graph.nodes[*at].position) : std::nullopt;
}

std::optional<canvas_segment> map_drawn_edge(skeleton_solver::graph const& graph, canvas_view view,
                                             skeleton_solver::interior_edge record)
{
    std::optional<std::size_t> const at = find_index(record.edge_id.value, graph.edges.size());
    if (!at)
    {
        return std::nullopt;
    }
    skeleton_solver::edge const& edge = graph.edges[*at];
    bool const is_drawn = classify_interior_edge(edge, record, std::nullopt, shown_moment::step).has_value();
    std::optional<canvas_point> const source = map_graph_node(graph, view, edge.source);
    if (!is_drawn || !source)
    {
        return std::nullopt;
    }
    if (!edge.target)
    {
        return canvas_segment{*source, get_stub_end(*source, edge.basis)};
    }
    std::optional<canvas_point> const target = map_graph_node(graph, view, *edge.target);
    if (!target)
    {
        return std::nullopt;
    }
    return canvas_segment{*source, *target};
}

// A basis with no direction leaves the stub at its source, as node 4's picture does. The canvas's y points down.
canvas_point get_stub_end(canvas_point source, skeleton_solver::vector2 basis)
{
    double const length = std::sqrt(std::fma(basis.x, basis.x, basis.y * basis.y));
    bool const has_direction = std::isfinite(length) && length > 0;
    if (!has_direction)
    {
        return source;
    }
    return {.x = std::fma(basis.x / length, stub_points, source.x),
            .y = std::fma(-basis.y / length, stub_points, source.y)};
}
}
}
