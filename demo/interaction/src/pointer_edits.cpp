#include "edge_ends.h"
#include "finite_point.h"
#include "loop_site.h"
#include "pointer_reach.h"
#include "positive_finite.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>

namespace skeleton_solver_demo
{
namespace detail
{
inline constexpr double drag_threshold = 3; // points of movement below which a press is no drag
inline constexpr double insert_reach = 15;  // points

struct nearest_insertion
{
    std::optional<insert_vertex> found;
    squared_distance away{std::numeric_limits<double>::infinity()};
};

struct canvas_press
{
    canvas_view view;
    canvas_point pointer;
};

// Takes the edge's insertion where it is in reach, nearer than the one held and at neither end of the edge.
void offer_insertion(nearest_insertion& best, loop_edge edge, caller_segment ends, canvas_press press);
// The point this share of the way along the edge; a coordinate that both ends share is kept bit for bit.
[[nodiscard]] skeleton_solver::vector2 get_point_at_share(caller_segment ends, double share);
[[nodiscard]] bool is_same_point(caller_segment points);
}

std::optional<move_vertex> make_drag_edit(vertex_drag drag, canvas_view view, canvas_point pointer)
{
    double const scale = view.camera.scale.value;
    double const travelled = detail::get_squared_distance({drag.pressed, pointer}).value;
    bool const is_drag =
        detail::is_positive_finite(scale) && travelled >= detail::drag_threshold * detail::drag_threshold;
    if (!is_drag)
    {
        return std::nullopt;
    }
    skeleton_solver::vector2 const moved{.x = drag.from.x + (pointer.x - drag.pressed.x) / scale,
                                         .y = drag.from.y - (pointer.y - drag.pressed.y) / scale};
    if (!detail::is_finite_point(moved))
    {
        return std::nullopt;
    }
    return move_vertex{.vertex = drag.vertex, .position = moved};
}

std::optional<insert_vertex> make_insert_edit(solve_input const& input, canvas_view view, canvas_point pointer)
{
    detail::nearest_pick vertex;
    detail::offer_input_vertices(vertex, input, view, pointer);
    if (!std::holds_alternative<std::monostate>(vertex.chosen))
    {
        return std::nullopt;
    }
    detail::nearest_insertion best;
    for (detail::loop_site const& site : detail::list_sites(input))
    {
        loop_edge const edge{.loop = skeleton_solver::loop_index{static_cast<int>(site.loop.value)},
                             .edge = skeleton_solver::input_edge_index{static_cast<int>(site.element.value)}};
        detail::offer_insertion(best, edge,
                                detail::get_edge_ends(input.loops[site.loop.value].vertices, site.element.value),
                                {.view = view, .pointer = pointer});
    }
    return best.found;
}

namespace detail
{
void offer_insertion(nearest_insertion& best, loop_edge edge, caller_segment ends, canvas_press press)
{
    std::optional<canvas_point> const from = map_to_canvas(press.view, ends[0]);
    std::optional<canvas_point> const to = map_to_canvas(press.view, ends[1]);
    if (!from || !to)
    {
        return;
    }
    segment_foot const foot = find_foot({*from, *to}, press.pointer);
    bool const is_nearer = foot.away.value <= insert_reach * insert_reach && foot.away.value < best.away.value;
    if (!is_nearer)
    {
        return;
    }
    skeleton_solver::vector2 const position = get_point_at_share(ends, foot.share);
    bool const is_at_an_end = is_same_point({position, ends[0]}) || is_same_point({position, ends[1]});
    if (is_at_an_end)
    {
        return;
    }
    best.found = insert_vertex{.edge = edge, .position = position};
    best.away = foot.away;
}

// The weighted mean keeps each coordinate finite where the ends are too far apart to subtract.
// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
skeleton_solver::vector2 get_point_at_share(caller_segment ends, double share)
{
    auto const [from, to] = ends;
    return {.x = from.x == to.x ? from.x : std::fma(share, to.x, (1 - share) * from.x),
            .y = from.y == to.y ? from.y : std::fma(share, to.y, (1 - share) * from.y)};
}

bool is_same_point(caller_segment points)
{
    return points[0].x == points[1].x && points[0].y == points[1].y;
}
}
}
