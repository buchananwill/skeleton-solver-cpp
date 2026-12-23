#include "canvas_arithmetic.h"

#include <skeleton_solver/strong_value.h>

#include <cmath>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
using resting_dot = skeleton_solver::strong_value<struct resting_dot_tag, double>;
using selected_dot = skeleton_solver::strong_value<struct selected_dot_tag, double>;

struct class_size
{
    stroke_width stroke;
    resting_dot resting;
    selected_dot selected;
};

inline constexpr double dash_length = 6;
inline constexpr double dash_gap = 4;
inline constexpr double dash_period = dash_length + dash_gap;

[[nodiscard]] class_size get_class_size(element_class drawn_as);
}

stroke_width get_stroke_width(element_class drawn_as)
{
    return detail::get_class_size(drawn_as).stroke;
}

dot_radius get_dot_radius(element_class drawn_as, emphasis drawn_with)
{
    detail::class_size const size = detail::get_class_size(drawn_as);
    return dot_radius{drawn_with == emphasis::selected ? size.selected.value : size.resting.value};
}

std::optional<segment_heading> find_heading(canvas_segment ends)
{
    auto const [from, to] = ends;
    double const across = to.x - from.x;
    double const down = to.y - from.y;
    canvas_point const span{.x = across, .y = down};
    double const length = std::sqrt(detail::get_dot_product(span, span));
    bool const has_length = length > 0;
    if (!has_length)
    {
        return std::nullopt;
    }
    return segment_heading{.step = canvas_offset{canvas_point{.x = across / length, .y = down / length}},
                           .length = segment_length{length}};
}

std::vector<canvas_segment> make_dashes(canvas_segment clipped)
{
    std::optional<segment_heading> const heading = find_heading(clipped);
    bool const is_dashable =
        heading && std::isfinite(heading->length.value) && heading->length.value <= longest_dashed_line;
    if (!is_dashable)
    {
        return {};
    }
    auto const [from, to] = clipped;
    double const length = heading->length.value;
    detail::canvas_direction const direction{heading->step.value};
    std::vector<canvas_segment> dashes;
    for (int place = 0; place * detail::dash_period < length; ++place)
    {
        double const start = place * detail::dash_period;
        double const stop = start + detail::dash_length;
        canvas_point const end = stop < length ? detail::get_point_along(from, direction, stop) : to;
        dashes.push_back({detail::get_point_along(from, direction, start), end});
    }
    return dashes;
}

namespace detail
{
class_size get_class_size(element_class drawn_as)
{
    switch (drawn_as)
    {
    case element_class::outline:
    case element_class::hole:
        return {.stroke = stroke_width{2}, .resting = resting_dot{4}, .selected = selected_dot{7}};
    case element_class::vertex:
        return {.stroke = stroke_width{0}, .resting = resting_dot{7}, .selected = selected_dot{7}};
    case element_class::skeleton:
    case element_class::culled:
    case element_class::open:
    case element_class::unresolved:
        return {.stroke = stroke_width{1.5}, .resting = resting_dot{4}, .selected = selected_dot{7}};
    case element_class::newly_targeted:
        return {.stroke = stroke_width{4.5}, .resting = resting_dot{4}, .selected = selected_dot{7}};
    case element_class::mark:
        return {.stroke = stroke_width{3}, .resting = resting_dot{12}, .selected = selected_dot{12}};
    case element_class::failed:
        return {.stroke = stroke_width{0}, .resting = resting_dot{0}, .selected = selected_dot{0}};
    }
    return {.stroke = stroke_width{0}, .resting = resting_dot{0}, .selected = selected_dot{0}};
}
}
}
