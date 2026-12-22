#include <array>
#include <cmath>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
struct class_size
{
    stroke_width stroke;
    dot_radius dot;
    dot_radius selected_dot;
};

inline constexpr double dash_length = 6;
inline constexpr double dash_period = 10; // a dash of 6 and a gap of 4
inline constexpr double longest_dashed_line = 1'000'000;

[[nodiscard]] class_size get_class_size(element_class drawn_as);
[[nodiscard]] canvas_point get_point_along(canvas_point from, canvas_point direction, double distance);
}

stroke_width get_stroke_width(element_class drawn_as)
{
    return detail::get_class_size(drawn_as).stroke;
}

dot_radius get_dot_radius(element_class drawn_as, emphasis drawn_with)
{
    detail::class_size const size = detail::get_class_size(drawn_as);
    return drawn_with == emphasis::selected ? size.selected_dot : size.dot;
}

std::vector<std::array<canvas_point, 2>> make_dashes(std::array<canvas_point, 2> clipped)
{
    canvas_point const from = clipped[0];
    canvas_point const to = clipped[1];
    double const across = to.x - from.x;
    double const down = to.y - from.y;
    double const length = std::sqrt(std::fma(across, across, down * down));
    bool const is_dashable = std::isfinite(length) && length > 0 && length <= detail::longest_dashed_line;
    if (!is_dashable)
    {
        return {};
    }
    canvas_point const direction{.x = across / length, .y = down / length};
    std::vector<std::array<canvas_point, 2>> dashes;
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
        return {.stroke = stroke_width{2}, .dot = dot_radius{4}, .selected_dot = dot_radius{7}};
    case element_class::vertex:
        return {.stroke = stroke_width{0}, .dot = dot_radius{7}, .selected_dot = dot_radius{7}};
    case element_class::skeleton:
    case element_class::culled:
    case element_class::open:
    case element_class::unresolved:
        return {.stroke = stroke_width{1.5}, .dot = dot_radius{4}, .selected_dot = dot_radius{7}};
    case element_class::newly_targeted:
        return {.stroke = stroke_width{4.5}, .dot = dot_radius{4}, .selected_dot = dot_radius{7}};
    case element_class::mark:
        return {.stroke = stroke_width{3}, .dot = dot_radius{12}, .selected_dot = dot_radius{12}};
    case element_class::failed:
        return {.stroke = stroke_width{0}, .dot = dot_radius{0}, .selected_dot = dot_radius{0}};
    }
    return {.stroke = stroke_width{0}, .dot = dot_radius{0}, .selected_dot = dot_radius{0}};
}

// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
canvas_point get_point_along(canvas_point from, canvas_point direction, double distance)
{
    return {.x = std::fma(direction.x, distance, from.x), .y = std::fma(direction.y, distance, from.y)};
}
}
}
