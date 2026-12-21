#pragma once

#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
enum class camera_call { opening_of_starting_input, opening_of_opened_case, unit, fit };

struct camera_row
{
    std::string name;
    skeleton_solver_demo::solve_input input;
    skeleton_solver_demo::canvas_size size;
    camera_call call{};
    std::optional<skeleton_solver_demo::camera> expected; // nothing where no camera results
};

enum class wheel_result { unmoved, zoomed, refused };

struct wheel_row
{
    std::string name;
    skeleton_solver_demo::solve_input input;
    skeleton_solver_demo::points_per_length scale;
    skeleton_solver_demo::wheel_notches turned;
    double expected{};
    double tolerance{};
    wheel_result result{};
};

// The scales the spec writes as decimals, such as 0.6, are what a division only approximates.
inline constexpr double decimal_scale_tolerance = 1e-12;
// The spec gives 136.36 for a notch out from 150, rounded to two decimals.
inline constexpr double two_decimals_tolerance = 0.005;
// What a pointer's canvas point may move by when the wheel zooms about it, the step being no dyadic fraction.
inline constexpr double pointer_return_tolerance = 1e-9;

// An input of one loop of these vertices at default options.
[[nodiscard]] skeleton_solver_demo::solve_input make_points_input(std::vector<skeleton_solver::vector2> vertices);
[[nodiscard]] skeleton_solver_demo::canvas_size make_size(skeleton_solver_demo::canvas_width width,
                                                          skeleton_solver_demo::canvas_height height);
[[nodiscard]] std::vector<camera_row> make_camera_rows();
[[nodiscard]] std::vector<wheel_row> make_wheel_rows();
}
