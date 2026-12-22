#include "graph_lines.h"

#include "canvas_arithmetic.h"
#include "graph_nodes.h"
#include "shown_result.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edge_class.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <span>
#include <vector>

namespace skeleton_solver_demo::detail
{
inline constexpr double stub_points = 24;

[[nodiscard]] previous_edges find_previous_edges(shown_solve solve);
[[nodiscard]] canvas_segment make_stub(canvas_point source, skeleton_solver::vector2 basis);

drawn_edges make_graph_lines(shown_solve solve, canvas_view view)
{
    skeleton_solver::graph const& graph = get_graph(solve);
    previous_edges const before = find_previous_edges(solve);
    shown_moment const moment = solve.snapshot ? shown_moment::step : shown_moment::result;
    drawn_edges drawn{.lines = {}, .unheld = not_drawn_count{0}};
    for (skeleton_solver::interior_edge const& interior : graph.interior_edges)
    {
        std::optional<std::size_t> const at = find_index(interior.edge_id.value, graph.edges.size());
        if (!at)
        {
            ++drawn.unheld.value;
            continue;
        }
        std::optional<element_class> const drawn_as =
            classify_interior_edge(graph.edges[*at], interior, before, moment);
        if (drawn_as)
        {
            drawn.lines.push_back({.edge = interior.edge_id,
                                   .drawn_as = *drawn_as,
                                   .ends = find_edge_ends(view, graph, graph.edges[*at])});
        }
    }
    return drawn;
}

std::optional<canvas_segment> find_edge_ends(canvas_view view, skeleton_solver::graph const& graph,
                                             skeleton_solver::edge edge)
{
    std::optional<canvas_point> const source = map_node(view, graph, edge.source);
    if (!source)
    {
        return std::nullopt;
    }
    if (!edge.target)
    {
        return make_stub(*source, edge.basis);
    }
    std::optional<canvas_point> const target = map_node(view, graph, *edge.target);
    if (!target)
    {
        return std::nullopt;
    }
    return canvas_segment{*source, *target};
}

previous_edges find_previous_edges(shown_solve solve)
{
    bool const has_step_before = solve.snapshot && *solve.snapshot > 0;
    if (!has_step_before)
    {
        return std::nullopt;
    }
    return std::span{solve.stepped.get().snapshots[*solve.snapshot - 1].edges};
}

canvas_segment make_stub(canvas_point source, skeleton_solver::vector2 basis)
{
    if (!gives_stub_direction(basis))
    {
        return {source, source};
    }
    canvas_direction const along{canvas_point{.x = basis.x, .y = -basis.y}};
    return {source, get_point_along(source, along, stub_points)};
}
}
