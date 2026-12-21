#include "graph_elements.h"

#include "panel_canvas.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edge_class.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/panel_view.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
void draw_interior_edge(panel_canvas& canvas, skeleton_solver::graph const& graph,
                        skeleton_solver::interior_edge interior, previous_edges before);
void draw_stub(panel_canvas& canvas, element_class drawn_as, std::optional<panel_point> source,
               skeleton_solver::vector2 basis);
[[nodiscard]] shown_moment get_shown_moment(panel_size size);
[[nodiscard]] std::optional<panel_point> map_node(panel_view view, skeleton_solver::graph const& graph,
                                                  skeleton_solver::node_id id);
[[nodiscard]] std::optional<panel_point>
map_element(panel_view view, skeleton_solver::graph const& graph,
            std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> element);

inline constexpr double stub_length = 400.0;
inline constexpr double farthest_basis = 2.0; // the largest component of a basis that gives a stub its direction

void draw_interior_edges(panel_canvas& canvas, skeleton_solver::graph const& graph, previous_edges before)
{
    for (auto const& interior : graph.interior_edges)
    {
        draw_interior_edge(canvas, graph, interior, before);
    }
}

void draw_diagnostic_marks(panel_canvas& canvas, skeleton_solver::solve_result const& result)
{
    for (auto const& diagnostic : result.diagnostics)
    {
        if (diagnostic.causality)
        {
            draw_dot_or_ring(canvas, element_class::mark,
                             map_element(canvas.view, result.graph, diagnostic.causality->element_id));
        }
    }
}

void draw_interior_edge(panel_canvas& canvas, skeleton_solver::graph const& graph,
                        skeleton_solver::interior_edge interior, previous_edges before)
{
    std::optional<std::size_t> const at = find_index(interior.edge_id.value, graph.edges.size());
    if (!at)
    {
        count_not_drawn(canvas);
        return;
    }
    skeleton_solver::edge const& edge = graph.edges[*at];
    std::optional<element_class> const drawn_as =
        classify_interior_edge(edge, interior, before, get_shown_moment(canvas.drawing.size));
    if (!drawn_as)
    {
        return;
    }
    std::optional<panel_point> const source = map_node(canvas.view, graph, edge.source);
    if (!edge.target)
    {
        draw_stub(canvas, *drawn_as, source, edge.basis);
        return;
    }
    draw_line(canvas, *drawn_as, {source, map_node(canvas.view, graph, *edge.target)});
}

// Each offset is truncated before it is added, so that no platform fuses its product into an addition.
void draw_stub(panel_canvas& canvas, element_class drawn_as, std::optional<panel_point> source,
               skeleton_solver::vector2 basis)
{
    if (!source)
    {
        count_not_drawn(canvas);
        return;
    }
    bool const has_drawable_basis = std::isfinite(basis.x) && std::isfinite(basis.y)
                                    && std::abs(basis.x) <= farthest_basis && std::abs(basis.y) <= farthest_basis;
    panel_point const end = has_drawable_basis ? panel_point{.x = source->x + static_cast<int>(stub_length * basis.x),
                                                             .y = source->y + static_cast<int>(-stub_length * basis.y)}
                                               : *source;
    draw_line(canvas, drawn_as, {source, end});
}

shown_moment get_shown_moment(panel_size size)
{
    return size == panel_size::large ? shown_moment::result : shown_moment::step;
}

std::optional<panel_point> map_node(panel_view view, skeleton_solver::graph const& graph, skeleton_solver::node_id id)
{
    std::optional<std::size_t> const at = find_index(id.value, graph.nodes.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_point(view, graph.nodes[*at].position);
}

std::optional<panel_point> map_element(panel_view view, skeleton_solver::graph const& graph,
                                       std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> element)
{
    if (std::holds_alternative<skeleton_solver::node_id>(element))
    {
        return map_node(view, graph, std::get<skeleton_solver::node_id>(element));
    }
    std::optional<std::size_t> const at = find_index(get_value(element), graph.edges.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_node(view, graph, graph.edges[*at].source);
}
}
