#include "input_elements.h"

#include "markup.h"
#include "number_text.h"
#include "panel_canvas.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/loop_class.h>
#include <skeleton_solver_demo/panel_view.h>
#include <string>
#include <vector>

namespace skeleton_solver_demo::detail
{
void draw_region(panel_canvas& canvas, input_loops const& loops);
[[nodiscard]] std::optional<std::string> make_region_outline(panel_view view,
                                                             std::vector<skeleton_solver::vector2> const& loop);
[[nodiscard]] std::optional<panel_point> map_input_vertex(panel_view view, input_loops const& loops,
                                                          skeleton_solver::loop_index loop,
                                                          skeleton_solver::input_vertex_index vertex);

void draw_input_edges(panel_canvas& canvas, input_loops const& loops)
{
    draw_region(canvas, loops);
    for (std::size_t place = 0; place < loops.size(); ++place)
    {
        std::vector<skeleton_solver::vector2> const& loop = loops[place];
        element_class const drawn_as = get_loop_class(place);
        for (std::size_t at = 0; at < loop.size(); ++at)
        {
            draw_line(canvas, drawn_as,
                      {map_point(canvas.view, loop[at]), map_point(canvas.view, loop[(at + 1) % loop.size()])});
        }
    }
}

void draw_input_vertices(panel_canvas& canvas, input_loops const& loops)
{
    for (auto const& loop : loops)
    {
        for (auto const& vertex : loop)
        {
            draw_dot_or_ring(canvas, element_class::vertex, map_point(canvas.view, vertex));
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
    skeleton_solver::loop_index const loop = refusal.loop.value_or(skeleton_solver::loop_index{0});
    skeleton_solver::input_vertex_index const vertex{get_value(*refusal.index)};
    draw_dot_or_ring(canvas, element_class::mark, map_input_vertex(canvas.view, loops, loop, vertex));
}

// The region is filled whole or not at all, as even-odd over only some of the loops would paint a hole as region.
void draw_region(panel_canvas& canvas, input_loops const& loops)
{
    std::string outlines;
    for (auto const& loop : loops)
    {
        std::optional<std::string> const outline = make_region_outline(canvas.view, loop);
        if (!outline)
        {
            return;
        }
        outlines += *outline;
    }
    if (!outlines.empty())
    {
        append_filled_path(canvas.drawing.elements, element_class::outline, text_content{outlines});
    }
}

// Nothing where a vertex of the loop cannot be drawn.
std::optional<std::string> make_region_outline(panel_view view, std::vector<skeleton_solver::vector2> const& loop)
{
    std::string outline;
    for (auto const& vertex : loop)
    {
        std::optional<panel_point> const point = map_point(view, vertex);
        if (!point)
        {
            return std::nullopt;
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

std::optional<panel_point> map_input_vertex(panel_view view, input_loops const& loops, skeleton_solver::loop_index loop,
                                            skeleton_solver::input_vertex_index vertex)
{
    std::optional<std::size_t> const at_loop = find_index(loop.value, loops.size());
    if (!at_loop)
    {
        return std::nullopt;
    }
    std::optional<std::size_t> const at = find_index(vertex.value, loops[*at_loop].size());
    if (!at)
    {
        return std::nullopt;
    }
    return map_point(view, loops[*at_loop][*at]);
}
}
