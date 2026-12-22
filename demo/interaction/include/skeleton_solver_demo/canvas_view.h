#pragma once

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <optional>

namespace skeleton_solver_demo
{
struct solve_input;

struct canvas_point // points from the canvas's top left, y down
{
    double x{};
    double y{};
};

using canvas_segment = std::array<canvas_point, 2>;

using canvas_offset = skeleton_solver::strong_value<struct canvas_offset_tag, canvas_point>;
using canvas_width = skeleton_solver::strong_value<struct canvas_width_tag, double>;
using canvas_height = skeleton_solver::strong_value<struct canvas_height_tag, double>;
using points_per_length = skeleton_solver::strong_value<struct points_per_length_tag, double>;
using zoom_factor = skeleton_solver::strong_value<struct zoom_factor_tag, double>;
using wheel_notches = skeleton_solver::strong_value<struct wheel_notches_tag, double>; // above 0 zooms in

enum class opening_kind { starting_input, opened_case };

struct canvas_size
{
    canvas_width width;
    canvas_height height;
};

struct camera
{
    points_per_length scale{1};
    skeleton_solver::vector2 centre;
};

struct canvas_view
{
    canvas_size size;
    skeleton_solver_demo::camera camera;
};

// No camera has a scale that is 0, negative or not finite, or a centre that is not finite. Where none results, the
// function gives nothing: a canvas not positive and finite, a shape no scale fits, or a view that is already unusable.
[[nodiscard]] std::optional<camera> make_opening_camera(solve_input const& input, canvas_size size,
                                                        opening_kind opened);
[[nodiscard]] camera make_unit_camera(solve_input const& input);
[[nodiscard]] std::optional<camera> fit_camera(solve_input const& input, canvas_size size);
[[nodiscard]] std::optional<camera> pan_camera(canvas_view view, canvas_offset moved);
[[nodiscard]] std::optional<camera> zoom_camera(canvas_view view, canvas_point fixed, zoom_factor factor);
[[nodiscard]] std::optional<camera> zoom_by_wheel(solve_input const& input, canvas_view view, canvas_point fixed,
                                                  wheel_notches turned);
[[nodiscard]] std::optional<canvas_point> map_to_canvas(canvas_view view, skeleton_solver::vector2 point);
[[nodiscard]] std::optional<skeleton_solver::vector2> map_to_caller(canvas_view view, canvas_point point);
}
