#include "canvas_lines.h"

#include "positive_finite.h"

#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_demo::detail
{
// The shares of a line, from 0 at its first end to 1 at its second, that are still on the canvas.
struct share_range
{
    double first{0};
    double last{1};
};

using axis_ends = std::array<double, 2>;

[[nodiscard]] bool is_zero_length(canvas_segment line);
[[nodiscard]] std::optional<canvas_segment> clip_to_canvas(canvas_segment line, canvas_size size);
[[nodiscard]] std::optional<share_range> narrow_to_span(share_range kept, axis_ends ends, double limit);
[[nodiscard]] canvas_point get_point_at(canvas_segment line, double share, canvas_size size);
[[nodiscard]] double get_coordinate_at(axis_ends ends, double share, double limit);

canvas_ends map_ends(canvas_view view, std::array<skeleton_solver::vector2, 2> ends)
{
    std::optional<canvas_point> const from = map_to_canvas(view, ends[0]);
    std::optional<canvas_point> const to = map_to_canvas(view, ends[1]);
    if (!from || !to)
    {
        return std::nullopt;
    }
    return canvas_segment{*from, *to};
}

void append_line(canvas_drawing& drawing, element_paint paint, canvas_ends ends, canvas_size size)
{
    if (!ends)
    {
        ++drawing.not_drawn.value;
        return;
    }
    if (is_zero_length(*ends))
    {
        append_dot(drawing, paint, (*ends)[0]);
        return;
    }
    std::optional<canvas_segment> const clipped = clip_to_canvas(*ends, size);
    if (clipped)
    {
        drawing.strokes.push_back({.drawn_as = paint.drawn_as, .emphasis = paint.emphasis, .ends = *clipped});
    }
}

void append_dot(canvas_drawing& drawing, element_paint paint, std::optional<canvas_point> centre)
{
    if (!centre)
    {
        ++drawing.not_drawn.value;
        return;
    }
    drawing.dots.push_back({.drawn_as = paint.drawn_as, .emphasis = paint.emphasis, .centre = *centre});
}

std::optional<canvas_point> find_line_middle(canvas_ends ends, canvas_size size)
{
    if (!ends)
    {
        return std::nullopt;
    }
    if (is_zero_length(*ends))
    {
        return (*ends)[0];
    }
    std::optional<canvas_segment> const clipped = clip_to_canvas(*ends, size);
    if (!clipped)
    {
        return std::nullopt;
    }
    return canvas_point{.x = std::midpoint((*clipped)[0].x, (*clipped)[1].x),
                        .y = std::midpoint((*clipped)[0].y, (*clipped)[1].y)};
}

bool is_zero_length(canvas_segment line)
{
    return line[0].x == line[1].x && line[0].y == line[1].y;
}

std::optional<canvas_segment> clip_to_canvas(canvas_segment line, canvas_size size)
{
    bool const has_canvas = is_positive_finite(size.width.value) && is_positive_finite(size.height.value);
    if (!has_canvas)
    {
        return std::nullopt;
    }
    std::optional<share_range> const across = narrow_to_span({}, {line[0].x, line[1].x}, size.width.value);
    if (!across)
    {
        return std::nullopt;
    }
    std::optional<share_range> const kept = narrow_to_span(*across, {line[0].y, line[1].y}, size.height.value);
    if (!kept)
    {
        return std::nullopt;
    }
    return canvas_segment{get_point_at(line, kept->first, size), get_point_at(line, kept->last, size)};
}

// Halving the ends keeps their difference finite however far apart they are.
std::optional<share_range> narrow_to_span(share_range kept, axis_ends ends, double limit)
{
    double const from = ends[0] / 2;
    double const step = ends[1] / 2 - from;
    if (step == 0)
    {
        bool const is_within = ends[0] >= 0 && ends[0] <= limit;
        return is_within ? std::optional{kept} : std::nullopt;
    }
    double const at_start = -from / step;
    double const at_limit = (limit / 2 - from) / step;
    share_range const narrowed{.first = (std::max)(kept.first, (std::min)(at_start, at_limit)),
                               .last = (std::min)(kept.last, (std::max)(at_start, at_limit))};
    if (!(narrowed.first < narrowed.last))
    {
        return std::nullopt;
    }
    return narrowed;
}

// An end that needs no clipping is kept bit for bit.
canvas_point get_point_at(canvas_segment line, double share, canvas_size size)
{
    if (share <= 0)
    {
        return line[0];
    }
    if (share >= 1)
    {
        return line[1];
    }
    return {.x = get_coordinate_at({line[0].x, line[1].x}, share, size.width.value),
            .y = get_coordinate_at({line[0].y, line[1].y}, share, size.height.value)};
}

// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
double get_coordinate_at(axis_ends ends, double share, double limit)
{
    return std::clamp(std::fma(share, ends[1], (1 - share) * ends[0]), 0.0, limit);
}
}
