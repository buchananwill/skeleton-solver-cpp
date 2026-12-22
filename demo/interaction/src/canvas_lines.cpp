#include "canvas_lines.h"

#include "canvas_arithmetic.h"
#include "positive_finite.h"

#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
using drawn_part = std::variant<canvas_point, canvas_segment>;

[[nodiscard]] std::optional<drawn_part> find_drawn_part(canvas_segment line, canvas_size size);
[[nodiscard]] bool is_zero_length(canvas_segment line);
[[nodiscard]] std::optional<canvas_segment> clip_to_canvas(canvas_segment line, canvas_size size);
[[nodiscard]] std::optional<canvas_segment> clip_across(canvas_segment line, double limit);
[[nodiscard]] canvas_point move_first_within(canvas_segment line, double limit);
[[nodiscard]] canvas_segment transpose(canvas_segment line);

std::optional<canvas_segment> map_ends(canvas_view view, std::array<skeleton_solver::vector2, 2> ends)
{
    std::optional<canvas_point> const from = map_to_canvas(view, ends[0]);
    std::optional<canvas_point> const to = map_to_canvas(view, ends[1]);
    if (!from || !to)
    {
        return std::nullopt;
    }
    return canvas_segment{*from, *to};
}

void append_line(canvas_drawing& drawing, element_paint paint, std::optional<canvas_segment> ends, canvas_size size)
{
    if (!ends)
    {
        ++drawing.not_drawn.value;
        return;
    }
    std::optional<drawn_part> const part = find_drawn_part(*ends, size);
    if (!part)
    {
        return;
    }
    if (std::holds_alternative<canvas_point>(*part))
    {
        append_dot(drawing, paint, std::get<canvas_point>(*part));
        return;
    }
    drawing.strokes.push_back(
        {.drawn_as = paint.drawn_as, .emphasis = paint.emphasis, .ends = std::get<canvas_segment>(*part)});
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

std::optional<canvas_point> find_line_middle(std::optional<canvas_segment> ends, canvas_size size)
{
    std::optional<drawn_part> const part = ends ? find_drawn_part(*ends, size) : std::nullopt;
    if (!part)
    {
        return std::nullopt;
    }
    if (std::holds_alternative<canvas_point>(*part))
    {
        return std::get<canvas_point>(*part);
    }
    canvas_segment const drawn = std::get<canvas_segment>(*part);
    return canvas_point{.x = std::midpoint(drawn[0].x, drawn[1].x), .y = std::midpoint(drawn[0].y, drawn[1].y)};
}

std::optional<drawn_part> find_drawn_part(canvas_segment line, canvas_size size)
{
    if (is_zero_length(line))
    {
        return drawn_part{line[0]};
    }
    std::optional<canvas_segment> const clipped = clip_to_canvas(line, size);
    if (!clipped)
    {
        return std::nullopt;
    }
    return drawn_part{*clipped};
}

bool is_zero_length(canvas_segment line)
{
    return line[0].x == line[1].x && line[0].y == line[1].y;
}

std::optional<canvas_segment> clip_to_canvas(canvas_segment line, canvas_size size)
{
    if (!has_area(size))
    {
        return std::nullopt;
    }
    std::optional<canvas_segment> const across = clip_across(line, size.width.value);
    if (!across)
    {
        return std::nullopt;
    }
    std::optional<canvas_segment> const down = clip_across(transpose(*across), size.height.value);
    bool const is_nothing_left = !down || is_zero_length(*down);
    if (is_nothing_left)
    {
        return std::nullopt;
    }
    return transpose(*down);
}

// Each end is cut in coordinates, as two shares along ends far beyond the canvas round to one number.
std::optional<canvas_segment> clip_across(canvas_segment line, double limit)
{
    bool const is_before = line[0].x < 0 && line[1].x < 0;
    bool const is_after = line[0].x > limit && line[1].x > limit;
    if (is_before || is_after)
    {
        return std::nullopt;
    }
    return canvas_segment{move_first_within(line, limit), move_first_within({line[1], line[0]}, limit)};
}

// An end that needs no cutting is kept bit for bit.
canvas_point move_first_within(canvas_segment line, double limit)
{
    double const bound = std::clamp(line[0].x, 0.0, limit);
    if (bound == line[0].x)
    {
        return line[0];
    }
    // A share measured from an end far beyond the canvas rounds to 1, which would lose the cut.
    bool const is_first_nearer = std::abs(line[0].x - bound) < std::abs(line[1].x - bound);
    canvas_segment const from_nearer = is_first_nearer ? line : canvas_segment{line[1], line[0]};
    double const mean =
        get_weighted_mean({from_nearer[0].y, from_nearer[1].y}, get_share({from_nearer[0].x, from_nearer[1].x}, bound));
    return {.x = bound, .y = std::clamp(mean, (std::min)(line[0].y, line[1].y), (std::max)(line[0].y, line[1].y))};
}

canvas_segment transpose(canvas_segment line)
{
    return {canvas_point{.x = line[0].y, .y = line[0].x}, canvas_point{.x = line[1].y, .y = line[1].x}};
}
}
