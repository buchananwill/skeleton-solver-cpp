#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <limits>
#include <optional>
#include <ranges>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_demo
{
namespace detail
{
using box_size = skeleton_solver::strong_value<struct box_size_tag, skeleton_solver::vector2>;

struct finite_box
{
    skeleton_solver::vector2 centre;
    box_size size;
};

inline constexpr double fit_fraction = 0.8;
inline constexpr double unit_size_clearance = 20;
inline constexpr double wheel_low_fraction = 0.01;
inline constexpr double wheel_high_multiple = 100;
inline constexpr double wheel_step_per_notch = 0.1;

template <typename Point>
[[nodiscard]] bool is_finite_point(Point point)
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}

// As the standard's lesser and greater of two, which give the first where neither is less.
[[nodiscard]] double pick_lesser(double first, double second);
[[nodiscard]] double pick_greater(double first, double second);
[[nodiscard]] std::optional<finite_box> find_finite_box(solve_input const& input);
[[nodiscard]] double get_fit_scale(box_size extent, canvas_size size);
[[nodiscard]] bool is_clear_at_unit_size(solve_input const& input, canvas_size size);
[[nodiscard]] camera rescale_camera(canvas_view view, canvas_point fixed, points_per_length scale);
}

camera make_opening_camera(solve_input const& input, canvas_size size, opening_kind opened)
{
    bool const is_unit_size = opened == opening_kind::starting_input && detail::is_clear_at_unit_size(input, size);
    return is_unit_size ? make_unit_camera(input) : fit_camera(input, size);
}

camera make_unit_camera(solve_input const& input)
{
    std::optional<detail::finite_box> const box = detail::find_finite_box(input);
    return camera{.scale = points_per_length{1}, .centre = box ? box->centre : skeleton_solver::vector2{}};
}

camera fit_camera(solve_input const& input, canvas_size size)
{
    std::optional<detail::finite_box> const box = detail::find_finite_box(input);
    if (!box)
    {
        return make_unit_camera(input);
    }
    return camera{.scale = points_per_length{detail::get_fit_scale(box->size, size)}, .centre = box->centre};
}

camera pan_camera(canvas_view view, canvas_offset moved)
{
    double const scale = view.camera.scale.value;
    return camera{.scale = view.camera.scale,
                  .centre = {.x = view.camera.centre.x - moved.value.x / scale,
                             .y = view.camera.centre.y + moved.value.y / scale}};
}

camera zoom_camera(canvas_view view, canvas_point fixed, zoom_factor factor)
{
    return detail::rescale_camera(view, fixed, points_per_length{view.camera.scale.value * factor.value});
}

camera zoom_by_wheel(solve_input const& input, canvas_view view, canvas_point fixed, wheel_notches turned)
{
    double const scale = view.camera.scale.value;
    double const fit_scale = fit_camera(input, view.size).scale.value;
    double const step = 1 + detail::wheel_step_per_notch * std::abs(turned.value);
    double const lowest = detail::wheel_low_fraction * detail::pick_lesser(1.0, fit_scale);
    double const highest = detail::wheel_high_multiple * detail::pick_greater(1.0, fit_scale);
    bool const is_zooming_in = turned.value > 0;
    double const zoomed = is_zooming_in ? detail::pick_greater(scale, detail::pick_lesser(scale * step, highest))
                                        : detail::pick_lesser(scale, detail::pick_greater(scale / step, lowest));
    if (zoomed == scale)
    {
        return view.camera;
    }
    return detail::rescale_camera(view, fixed, points_per_length{zoomed});
}

std::optional<canvas_point> map_to_canvas(canvas_view view, skeleton_solver::vector2 point)
{
    double const scale = view.camera.scale.value;
    canvas_point const mapped{.x = view.size.width.value / 2 + (point.x - view.camera.centre.x) * scale,
                              .y = view.size.height.value / 2 - (point.y - view.camera.centre.y) * scale};
    if (!detail::is_finite_point(mapped))
    {
        return std::nullopt;
    }
    return mapped;
}

std::optional<skeleton_solver::vector2> map_to_caller(canvas_view view, canvas_point point)
{
    double const scale = view.camera.scale.value;
    skeleton_solver::vector2 const mapped{.x = view.camera.centre.x + (point.x - view.size.width.value / 2) / scale,
                                          .y = view.camera.centre.y - (point.y - view.size.height.value / 2) / scale};
    if (!detail::is_finite_point(mapped))
    {
        return std::nullopt;
    }
    return mapped;
}

namespace detail
{
double pick_lesser(double first, double second)
{
    return second < first ? second : first;
}

double pick_greater(double first, double second)
{
    return first < second ? second : first;
}

std::optional<finite_box> find_finite_box(solve_input const& input)
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    double low_x = infinity;
    double high_x = -infinity;
    double low_y = infinity;
    double high_y = -infinity;
    for (auto const& vertex : input.loops | std::views::transform(&input_loop::vertices) | std::views::join)
    {
        if (is_finite_point(vertex))
        {
            low_x = pick_lesser(low_x, vertex.x);
            high_x = pick_greater(high_x, vertex.x);
            low_y = pick_lesser(low_y, vertex.y);
            high_y = pick_greater(high_y, vertex.y);
        }
    }
    bool const has_finite_vertex = low_x <= high_x;
    if (!has_finite_vertex)
    {
        return std::nullopt;
    }
    return finite_box{.centre = {.x = (low_x + high_x) / 2, .y = (low_y + high_y) / 2},
                      .size = box_size{skeleton_solver::vector2{.x = high_x - low_x, .y = high_y - low_y}}};
}

double get_fit_scale(box_size extent, canvas_size size)
{
    double const reach_x = fit_fraction * size.width.value;
    double const reach_y = fit_fraction * size.height.value;
    bool const has_width = extent.value.x != 0;
    bool const has_height = extent.value.y != 0;
    if (has_width && has_height)
    {
        return pick_lesser(reach_x / extent.value.x, reach_y / extent.value.y);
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
    bool const is_clear_across = box->size.value.x + 2 * unit_size_clearance <= size.width.value;
    bool const is_clear_down = box->size.value.y + 2 * unit_size_clearance <= size.height.value;
    return is_clear_across && is_clear_down;
}

camera rescale_camera(canvas_view view, canvas_point fixed, points_per_length scale)
{
    double const across = fixed.x - view.size.width.value / 2;
    double const down = fixed.y - view.size.height.value / 2;
    double const was = view.camera.scale.value;
    skeleton_solver::vector2 const under{.x = view.camera.centre.x + across / was,
                                         .y = view.camera.centre.y - down / was};
    return camera{.scale = scale, .centre = {.x = under.x - across / scale.value, .y = under.y + down / scale.value}};
}
}
}
