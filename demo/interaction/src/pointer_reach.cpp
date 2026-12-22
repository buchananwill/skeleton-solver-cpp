#include "pointer_reach.h"

#include "loop_site.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_demo::detail
{
// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
squared_distance get_squared_distance(canvas_segment ends)
{
    double const across = ends[1].x - ends[0].x;
    double const down = ends[1].y - ends[0].y;
    return squared_distance{std::fma(across, across, down * down)};
}

segment_foot find_foot(canvas_segment ends, canvas_point pointer)
{
    double const across = ends[1].x - ends[0].x;
    double const down = ends[1].y - ends[0].y;
    double const length_squared = get_squared_distance(ends).value;
    double const along = std::fma(pointer.x - ends[0].x, across, (pointer.y - ends[0].y) * down);
    double const share = length_squared > 0 ? std::clamp(along / length_squared, 0.0, 1.0) : 0.0;
    canvas_point const foot{.x = std::fma(share, across, ends[0].x), .y = std::fma(share, down, ends[0].y)};
    return {.share = share, .away = get_squared_distance({foot, pointer})};
}

void offer_input_vertices(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer)
{
    for (loop_site const& site : list_sites(input))
    {
        std::optional<canvas_point> const point =
            map_to_canvas(view, input.loops[site.loop.value].vertices[site.element.value]);
        if (point)
        {
            offer_element(
                best,
                loop_vertex{.loop = skeleton_solver::loop_index{static_cast<int>(site.loop.value)},
                            .vertex = skeleton_solver::input_vertex_index{static_cast<int>(site.element.value)}},
                get_squared_distance({*point, pointer}));
        }
    }
}
}
