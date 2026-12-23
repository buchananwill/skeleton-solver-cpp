#include "caller_offset.h"
#include "finite_point.h"
#include "positive_finite.h"

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/vertex_box.h>

namespace skeleton_solver_demo
{
namespace detail
{
using box_extent = skeleton_solver::strong_value<struct box_extent_tag, skeleton_solver::vector2>;

struct finite_box
{
    skeleton_solver::vector2 centre;
    box_extent extent;
};

inline constexpr double fit_fraction = 0.8;
inline constexpr double unit_size_clearance = 20;
inline constexpr double wheel_low_fraction = 0.01;
inline constexpr double wheel_high_multiple = 100;
inline constexpr double wheel_step_per_notch = 0.1;

[[nodiscard]] bool is_usable_view(canvas_view view);
[[nodiscard]] canvas_point get_middle(canvas_size size);
[[nodiscard]] std::optional<finite_box> find_finite_box(solve_input const& input);
[[nodiscard]] double get_fit_scale(box_extent extent, canvas_size size);
[[nodiscard]] bool is_clear_at_unit_size(solve_input const& input, canvas_size size);
[[nodiscard]] std::optional<camera> make_checked_camera(points_per_length scale, skeleton_solver::vector2 centre);
[[nodiscard]] std::optional<camera> rescale_camera(canvas_view view, canvas_point fixed, points_per_length scale);
// A scale already beyond a limit is never moved backwards.
[[nodiscard]] double get_zoomed_in(double scale, double step, double highest);
[[nodiscard]] double get_zoomed_out(double scale, double step, double lowest);
}

std::optional<camera> make_opening_camera(solve_input const& input, canvas_size size, opening_kind opened)
{
    bool const is_unit_size = opened == opening_kind::starting_input && detail::is_clear_at_unit_size(input, size);
    if (is_unit_size)
    {
        return make_unit_camera(input);
    }
    return fit_camera(input, size);
}

camera make_unit_camera(solve_input const& input)
{
    std::optional<detail::finite_box> const box = detail::find_finite_box(input);
    return camera{.scale = points_per_length{1}, .centre = box ? box->centre : skeleton_solver::vector2{}};
}

std::optional<camera> fit_camera(solve_input const& input, canvas_size size)
{
    if (!detail::has_area(size))
    {
        return std::nullopt;
    }
    std::optional<detail::finite_box> const box = detail::find_finite_box(input);
    if (!box)
    {
        return make_unit_camera(input);
    }
    return detail::make_checked_camera(points_per_length{detail::get_fit_scale(box->extent, size)}, box->centre);
}

std::optional<camera> pan_camera(canvas_view view, canvas_offset moved)
{
    if (!detail::is_usable_view(view))
    {
        return std::nullopt;
    }
    canvas_offset const against{canvas_point{.x = -moved.value.x, .y = -moved.value.y}};
    return detail::make_checked_camera(view.camera.scale,
                                       detail::move_by_offset(view.camera.centre, against, view.camera.scale));
}

std::optional<camera> zoom_camera(canvas_view view, canvas_point fixed, zoom_factor factor)
{
    return detail::rescale_camera(view, fixed, points_per_length{view.camera.scale.value * factor.value});
}

std::optional<camera> zoom_by_wheel(solve_input const& input, canvas_view view, canvas_point fixed,
                                    wheel_notches turned)
{
    if (!detail::is_usable_view(view))
    {
        return std::nullopt;
    }
    double const scale = view.camera.scale.value;
    std::optional<camera> const fit = fit_camera(input, view.size);
    double const fit_scale = fit ? fit->scale.value : 1.0;
    double const step = std::fma(detail::wheel_step_per_notch, std::abs(turned.value), 1.0);
    double const lowest = detail::wheel_low_fraction * (std::min)(1.0, fit_scale);
    double const highest = detail::wheel_high_multiple * (std::max)(1.0, fit_scale);
    bool const is_zooming_in = turned.value > 0;
    double const zoomed =
        is_zooming_in ? detail::get_zoomed_in(scale, step, highest) : detail::get_zoomed_out(scale, step, lowest);
    if (zoomed == scale)
    {
        return view.camera;
    }
    return detail::rescale_camera(view, fixed, points_per_length{zoomed});
}

// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
std::optional<canvas_point> map_to_canvas(canvas_view view, skeleton_solver::vector2 point)
{
    double const scale = view.camera.scale.value;
    if (!detail::is_positive_finite(scale))
    {
        return std::nullopt;
    }
    canvas_point const middle = detail::get_middle(view.size);
    canvas_point const mapped{.x = std::fma(point.x - view.camera.centre.x, scale, middle.x),
                              .y = std::fma(view.camera.centre.y - point.y, scale, middle.y)};
    if (!detail::is_finite_point(mapped))
    {
        return std::nullopt;
    }
    return mapped;
}

std::optional<skeleton_solver::vector2> map_to_caller(canvas_view view, canvas_point point)
{
    double const scale = view.camera.scale.value;
    if (!detail::is_positive_finite(scale))
    {
        return std::nullopt;
    }
    canvas_point const middle = detail::get_middle(view.size);
    canvas_offset const from_middle{canvas_point{.x = point.x - middle.x, .y = point.y - middle.y}};
    skeleton_solver::vector2 const mapped = detail::move_by_offset(view.camera.centre, from_middle, view.camera.scale);
    if (!detail::is_finite_point(mapped))
    {
        return std::nullopt;
    }
    return mapped;
}

namespace detail
{
skeleton_solver::vector2 move_by_offset(skeleton_solver::vector2 from, canvas_offset moved, points_per_length scale)
{
    return {.x = from.x + moved.value.x / scale.value, .y = from.y - moved.value.y / scale.value};
}

bool is_positive_finite(double value)
{
    return value > 0 && std::isfinite(value);
}

bool has_area(canvas_size size)
{
    return is_positive_finite(size.width.value) && is_positive_finite(size.height.value);
}

bool is_usable_view(canvas_view view)
{
    return is_positive_finite(view.camera.scale.value) && is_finite_point(view.camera.centre);
}

canvas_point get_middle(canvas_size size)
{
    return {.x = size.width.value / 2, .y = size.height.value / 2};
}

std::optional<finite_box> find_finite_box(solve_input const& input)
{
    finite_vertices finite;
    for (input_loop const& loop : input.loops)
    {
        append_finite_vertices(loop.vertices, finite);
    }
    std::optional<vertex_box> const box = find_vertex_box(finite.value);
    if (!box)
    {
        return std::nullopt;
    }
    return finite_box{.centre = {.x = box->least.value.x / 2 + box->greatest.value.x / 2,
                                 .y = box->least.value.y / 2 + box->greatest.value.y / 2},
                      .extent = box_extent{skeleton_solver::vector2{.x = box->greatest.value.x - box->least.value.x,
                                                                    .y = box->greatest.value.y - box->least.value.y}}};
}

double get_fit_scale(box_extent extent, canvas_size size)
{
    double const reach_x = fit_fraction * size.width.value;
    double const reach_y = fit_fraction * size.height.value;
    bool const has_width = extent.value.x != 0;
    bool const has_height = extent.value.y != 0;
    if (has_width && has_height)
    {
        return (std::min)(reach_x / extent.value.x, reach_y / extent.value.y);
    }
    if (has_width)
    {
        return reach_x / extent.value.x;
    }
    if (has_height)
    {
        return reach_y / extent.value.y;
    }
    return 1;
}

bool is_clear_at_unit_size(solve_input const& input, canvas_size size)
{
    std::optional<finite_box> const box = find_finite_box(input);
    if (!box)
    {
        return true;
    }
    bool const is_clear_across = box->extent.value.x + 2 * unit_size_clearance <= size.width.value;
    bool const is_clear_down = box->extent.value.y + 2 * unit_size_clearance <= size.height.value;
    return is_clear_across && is_clear_down;
}

std::optional<camera> make_checked_camera(points_per_length scale, skeleton_solver::vector2 centre)
{
    if (!is_positive_finite(scale.value) || !is_finite_point(centre))
    {
        return std::nullopt;
    }
    return camera{.scale = scale, .centre = centre};
}

std::optional<camera> rescale_camera(canvas_view view, canvas_point fixed, points_per_length scale)
{
    std::optional<skeleton_solver::vector2> const under = map_to_caller(view, fixed);
    if (!under)
    {
        return std::nullopt;
    }
    canvas_point const middle = get_middle(view.size);
    canvas_offset const to_middle{canvas_point{.x = -(fixed.x - middle.x), .y = -(fixed.y - middle.y)}};
    return make_checked_camera(scale, move_by_offset(*under, to_middle, scale));
}

double get_zoomed_in(double scale, double step, double highest)
{
    return (std::max)(scale, (std::min)(scale * step, highest));
}

double get_zoomed_out(double scale, double step, double lowest)
{
    return (std::min)(scale, (std::max)(scale / step, lowest));
}
}
}
