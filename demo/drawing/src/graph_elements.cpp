#include "graph_elements.h"

#include "element_class.h"
#include "number_text.h"
#include "panel_canvas.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
void draw_region(panel_canvas& canvas, input_loops const& loops);
[[nodiscard]] std::string make_region_outline(panel_view const& view,
                                              std::vector<skeleton_solver::vector2> const& loop);
void draw_interior_edge(panel_canvas& canvas, skeleton_solver::graph const& graph,
                        skeleton_solver::interior_edge const& interior, panel_history const& history);
void draw_stub(panel_canvas& canvas, element_class drawn_as, std::optional<panel_point> source,
               skeleton_solver::vector2 basis);
[[nodiscard]] bool is_newly_targeted(panel_history const& history, std::size_t at, skeleton_solver::node_id target);
[[nodiscard]] std::optional<std::size_t> find_index(int id, std::size_t count);
[[nodiscard]] std::optional<panel_point> map_node(panel_view const& view, skeleton_solver::graph const& graph,
                                                  skeleton_solver::node_id id);
[[nodiscard]] std::optional<panel_point>
map_element(panel_view const& view, skeleton_solver::graph const& graph,
            std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> element);

inline constexpr double stub_length = 400.0;

void draw_input_edges(panel_canvas& canvas, input_loops const& loops)
{
    draw_region(canvas, loops);
    for (std::size_t place = 0; place < loops.size(); ++place)
    {
        std::vector<skeleton_solver::vector2> const& loop = loops[place];
        element_class const drawn_as = place == 0 ? element_class::outline : element_class::hole;
        for (std::size_t at = 0; at < loop.size(); ++at)
        {
            draw_line(canvas, drawn_as,
                      {map_point(canvas.view, loop[at]), map_point(canvas.view, loop[(at + 1) % loop.size()])});
        }
    }
}

void draw_interior_edges(panel_canvas& canvas, skeleton_solver::graph const& graph, panel_history const& history)
{
    for (auto const& interior : graph.interior_edges)
    {
        draw_interior_edge(canvas, graph, interior, history);
    }
}

void draw_input_vertices(panel_canvas& canvas, input_loops const& loops)
{
    for (auto const& loop : loops)
    {
        for (auto const& vertex : loop)
        {
            draw_circle(canvas, element_class::vertex, map_point(canvas.view, vertex));
        }
    }
}

void draw_diagnostic_marks(panel_canvas& canvas, skeleton_solver::solve_result const& result)
{
    for (auto const& diagnostic : result.diagnostics)
    {
        if (diagnostic.causality)
        {
            draw_circle(canvas, element_class::mark,
                        map_element(canvas.view, result.graph, diagnostic.causality->element_id));
        }
    }
}

void draw_refusal_mark(panel_canvas& canvas, input_loops const& loops, skeleton_solver::input_refusal const& refusal)
{
    if (!refusal.index)
    {
        return;
    }
    // An index with no loop named is the outline's, and an edge is marked at its source vertex.
    int const loop_place = refusal.loop ? refusal.loop->value : 0;
    int const vertex_place = std::visit([](auto const& index) { return index.value; }, *refusal.index);
    std::optional<std::size_t> const loop = find_index(loop_place, loops.size());
    if (!loop)
    {
        count_not_drawn(canvas);
        return;
    }
    std::optional<std::size_t> const vertex = find_index(vertex_place, loops[*loop].size());
    if (!vertex)
    {
        count_not_drawn(canvas);
        return;
    }
    draw_circle(canvas, element_class::mark, map_point(canvas.view, loops[*loop][*vertex]));
}

// A loop with a vertex that cannot be drawn is not filled, as its fill would draw a line to that vertex.
void draw_region(panel_canvas& canvas, input_loops const& loops)
{
    std::string outlines;
    for (auto const& loop : loops)
    {
        outlines += make_region_outline(canvas.view, loop);
    }
    if (!outlines.empty())
    {
        canvas.elements += R"(<path fill="#f0f0f0" fill-rule="evenodd" d=")";
        canvas.elements += outlines;
        canvas.elements += "\"/>\n";
    }
}

std::string make_region_outline(panel_view const& view, std::vector<skeleton_solver::vector2> const& loop)
{
    std::string outline;
    for (auto const& vertex : loop)
    {
        std::optional<panel_point> const point = map_point(view, vertex);
        if (!point)
        {
            return {};
        }
        outline += outline.empty() ? "M" : "L";
        outline += make_integer_text(point->x);
        outline += ' ';
        outline += make_integer_text(point->y);
    }
    if (!outline.empty())
    {
        outline += 'Z';
    }
    return outline;
}

void draw_interior_edge(panel_canvas& canvas, skeleton_solver::graph const& graph,
                        skeleton_solver::interior_edge const& interior, panel_history const& history)
{
    std::optional<std::size_t> const at = find_index(interior.edge_id.value, graph.edges.size());
    if (!at)
    {
        count_not_drawn(canvas);
        return;
    }
    skeleton_solver::edge const& edge = graph.edges[*at];
    if (interior.culled && !edge.target)
    {
        return;
    }
    std::optional<panel_point> const source = map_node(canvas.view, graph, edge.source);
    if (!edge.target)
    {
        draw_stub(canvas, history.stub, source, edge.basis);
        return;
    }
    element_class const live =
        is_newly_targeted(history, *at, *edge.target) ? element_class::newly_targeted : element_class::skeleton;
    draw_line(canvas, interior.culled ? element_class::culled : live,
              {source, map_node(canvas.view, graph, *edge.target)});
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
    bool const has_direction = std::abs(basis.x) <= 2.0 && std::abs(basis.y) <= 2.0;
    panel_point const end = has_direction ? panel_point{.x = source->x + static_cast<int>(stub_length * basis.x),
                                                        .y = source->y + static_cast<int>(-stub_length * basis.y)}
                                          : *source;
    draw_line(canvas, drawn_as, {source, end});
}

bool is_newly_targeted(panel_history const& history, std::size_t at, skeleton_solver::node_id target)
{
    if (!history.before)
    {
        return false;
    }
    bool const had_target = at < history.before->size() && (*history.before)[at].target == target;
    return !had_target;
}

std::optional<std::size_t> find_index(int id, std::size_t count)
{
    if (id < 0 || std::cmp_greater_equal(id, count))
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(id);
}

std::optional<panel_point> map_node(panel_view const& view, skeleton_solver::graph const& graph,
                                    skeleton_solver::node_id id)
{
    std::optional<std::size_t> const at = find_index(id.value, graph.nodes.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_point(view, graph.nodes[*at].position);
}

std::optional<panel_point> map_element(panel_view const& view, skeleton_solver::graph const& graph,
                                       std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> element)
{
    if (std::holds_alternative<skeleton_solver::node_id>(element))
    {
        return map_node(view, graph, std::get<skeleton_solver::node_id>(element));
    }
    std::optional<std::size_t> const at =
        find_index(std::get<skeleton_solver::edge_id>(element).value, graph.edges.size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_node(view, graph, graph.edges[*at].source);
}
}
