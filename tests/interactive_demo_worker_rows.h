#pragma once

#include <skeleton_solver/vector2.h>

#include <array>
#include <skeleton_solver_demo/solve_input.h>
#include <span>

namespace skeleton_solver_tests::detail
{
// Each clockwise with y up.
inline constexpr std::array<skeleton_solver::vector2, 6> worker_l{
    {{.x = 0, .y = 0}, {.x = 0, .y = 2}, {.x = 1, .y = 2}, {.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 2, .y = 0}}};
inline constexpr std::array<skeleton_solver::vector2, 4> worker_rectangle{
    {{.x = 0, .y = 0}, {.x = 0, .y = 2}, {.x = 4, .y = 2}, {.x = 4, .y = 0}}};

// The outline alone, unweighted, at default options.
[[nodiscard]] skeleton_solver_demo::solve_input make_outline_input(std::span<skeleton_solver::vector2 const> outline);
}
