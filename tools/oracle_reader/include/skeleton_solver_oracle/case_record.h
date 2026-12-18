#pragma once

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <skeleton_solver_oracle/read_result.h>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
struct case_loop
{
    std::vector<skeleton_solver::vector2> vertices;
    std::optional<std::vector<double>> weights; // empty optional: `-`
};

struct case_input
{
    std::vector<case_loop> loops;
    std::optional<skeleton_solver::perceptual_floor_length> perceptual_floor;
    std::optional<skeleton_solver::noise_floor_length> noise_floor;
    skeleton_solver::winding_policy winding{};
};

struct case_record
{
    case_input input;
    skeleton_solver::stepped_solve_outcome outcome;
};

[[nodiscard]] read_result<case_record> read_case(std::string_view text);
}
