#pragma once

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
// The corners of the square that the edit rows start from, clockwise with y up.
inline constexpr skeleton_solver::vector2 corner_a{.x = 0, .y = 0};
inline constexpr skeleton_solver::vector2 corner_b{.x = 0, .y = 4};
inline constexpr skeleton_solver::vector2 corner_c{.x = 4, .y = 4};
inline constexpr skeleton_solver::vector2 corner_d{.x = 4, .y = 0};

struct edit_row
{
    std::string name;
    skeleton_solver_demo::solve_input start;
    skeleton_solver_demo::edit change;
    std::optional<skeleton_solver_demo::solve_input> expected; // nothing where the edit changes nothing
};

// An input of these loops at default options.
[[nodiscard]] skeleton_solver_demo::solve_input make_loops_input(std::vector<skeleton_solver_demo::input_loop> loops);
// The square a, b, c, d, weighted by these, or unweighted where there are none.
[[nodiscard]] skeleton_solver_demo::input_loop make_square_loop(std::vector<double> weights);
// The square as an outline alone.
[[nodiscard]] skeleton_solver_demo::solve_input make_square_input(std::vector<double> weights);
// The square as an outline alone, with these options.
[[nodiscard]] skeleton_solver_demo::solve_input
make_square_with_options(std::optional<skeleton_solver::perceptual_floor_length> perceptual,
                         std::optional<skeleton_solver::noise_floor_length> noise,
                         skeleton_solver::winding_policy winding);

[[nodiscard]] std::vector<edit_row> make_move_rows();
[[nodiscard]] std::vector<edit_row> make_insert_rows();
[[nodiscard]] std::vector<edit_row> make_delete_rows();
[[nodiscard]] std::vector<edit_row> make_hole_rows();
[[nodiscard]] std::vector<edit_row> make_reverse_rows();
[[nodiscard]] std::vector<edit_row> make_weight_rows();
[[nodiscard]] std::vector<edit_row> make_option_rows();
}
