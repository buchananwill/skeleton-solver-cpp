#include "caller_offset.h"
#include "canvas_arithmetic.h"
#include "edge_ends.h"
#include "finite_point.h"
#include "input_lines.h"
#include "pointer_reach.h"
#include "positive_finite.h"
#include "same_point.h"
#include "segment_foot.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_demo
{
namespace detail
{
inline constexpr double drag_threshold = 3; // points of movement below which a press is no drag
inline constexpr double insert_reach = 15;  // points
inline constexpr double landing_slack = 1;  // points

struct nearest_insertion
{
    std::optional<insert_vertex> found;
    squared_distance away{std::numeric_limits<double>::infinity()};
};

// The insertion that the edge offers, nothing at an end of the edge or where no position of it lands at the foot.
[[nodiscard]] nearest_insertion find_insertion(input_line const& line, caller_segment ends, canvas_view view,
                                               canvas_point pointer);
// The caller's point of the edge that the canvas draws at the foot.
[[nodiscard]] skeleton_solver::vector2 get_point_at_foot(caller_segment ends, canvas_segment drawn, canvas_point foot);
// A coordinate that both ends share is kept bit for bit.
[[nodiscard]] skeleton_solver::vector2 get_point_at_share(caller_segment ends, line_share share);
}

std::optional<move_vertex> make_drag_edit(vertex_drag drag, canvas_view view, canvas_point pointer)
{
    bool const has_scale = detail::is_positive_finite(view.camera.scale.value);
    double const travelled_squared = detail::get_squared_distance({drag.pressed, pointer}).value;
    bool const is_drag = travelled_squared >= detail::drag_threshold * detail::drag_threshold;
    if (!has_scale || !is_drag)
    {
        return std::nullopt;
    }
    canvas_offset const travelled{canvas_point{.x = pointer.x - drag.pressed.x, .y = pointer.y - drag.pressed.y}};
    skeleton_solver::vector2 const moved = detail::move_by_offset(drag.from, travelled, view.camera.scale);
    if (!detail::is_finite_point(moved))
    {
        return std::nullopt;
    }
    return move_vertex{.vertex = drag.vertex, .position = moved};
}

std::optional<insert_vertex> make_insert_edit(solve_input const& input, canvas_view view, canvas_point pointer)
{
    detail::nearest_pick vertex_pick;
    detail::offer_input_vertices(vertex_pick, input, view, pointer);
    if (detail::has_chosen(vertex_pick))
    {
        return std::nullopt;
    }
    detail::nearest_insertion best;
    for (detail::input_line const& line : detail::make_input_lines(input, view))
    {
        auto const loop_at = static_cast<std::size_t>(line.edge.loop.value);
        auto const edge_at = static_cast<std::size_t>(line.edge.edge.value);
        detail::nearest_insertion const offered =
            detail::find_insertion(line, detail::get_edge_ends(input.loops[loop_at].vertices, edge_at), view, pointer);
        if (offered.found && detail::is_nearer_within(offered.away, best, detail::insert_reach))
        {
            best = offered;
        }
    }
    return best.found;
}

namespace detail
{
nearest_insertion find_insertion(input_line const& line, caller_segment ends, canvas_view view, canvas_point pointer)
{
    std::optional<segment_foot> const foot = line.ends ? find_foot(*line.ends, view.size, pointer) : std::nullopt;
    if (!foot || is_same_point((*line.ends)[0], (*line.ends)[1]))
    {
        return {};
    }
    skeleton_solver::vector2 const position = get_point_at_foot(ends, *line.ends, foot->at);
    std::optional<canvas_point> const landed = map_to_canvas(view, position);
    bool const is_at_foot = landed && get_squared_distance({*landed, foot->at}).value <= landing_slack * landing_slack;
    bool const is_at_an_end = is_same_point(position, ends[0]) || is_same_point(position, ends[1]);
    if (!is_at_foot || is_at_an_end)
    {
        return {};
    }
    return {.found = insert_vertex{.edge = line.edge, .position = position}, .away = foot->away};
}

// The share is read along the axis the edge runs further on and from the end nearer the foot, as a share measured from
// an end far beyond the canvas rounds to 1.
skeleton_solver::vector2 get_point_at_foot(caller_segment ends, canvas_segment drawn, canvas_point foot)
{
    bool const is_second_nearer =
        get_squared_distance({foot, drawn[1]}).value < get_squared_distance({foot, drawn[0]}).value;
    canvas_segment const from_nearer = is_second_nearer ? canvas_segment{drawn[1], drawn[0]} : drawn;
    auto const [near_end, far_end] = from_nearer;
    bool const is_mostly_across = std::abs(far_end.x / 2 - near_end.x / 2) >= std::abs(far_end.y / 2 - near_end.y / 2);
    line_share const share =
        is_mostly_across ? get_share({near_end.x, far_end.x}, foot.x) : get_share({near_end.y, far_end.y}, foot.y);
    caller_segment const ordered = is_second_nearer ? caller_segment{ends[1], ends[0]} : ends;
    return get_point_at_share(ordered, line_share{std::clamp(share.value, 0.0, 1.0)});
}

skeleton_solver::vector2 get_point_at_share(caller_segment ends, line_share share)
{
    auto const [from, to] = ends;
    return {.x = from.x == to.x ? from.x : get_weighted_mean({from.x, to.x}, share),
            .y = from.y == to.y ? from.y : get_weighted_mean({from.y, to.y}, share)};
}
}
}
