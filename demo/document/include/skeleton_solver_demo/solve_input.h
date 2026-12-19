#pragma once

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <vector>

namespace skeleton_solver_demo
{
struct input_loop
{
    std::vector<skeleton_solver::vector2> vertices;
    std::vector<double> weights; // empty: all ones
};

struct solve_input // what one solve is given, owned
{
    std::vector<input_loop> loops; // 0 the outline
    std::optional<skeleton_solver::perceptual_floor_length> perceptual_floor;
    std::optional<skeleton_solver::noise_floor_length> noise_floor;
    skeleton_solver::winding_policy winding{skeleton_solver::winding_policy::normalise};
};

[[nodiscard]] solve_input make_starting_input();
}
