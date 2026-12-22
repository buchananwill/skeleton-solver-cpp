#pragma once

#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>

#include <cstdint>

namespace skeleton_solver_demo
{
using solve_generation = skeleton_solver::strong_value<struct solve_generation_tag, std::uint64_t>;

struct solved_outcome
{
    solve_generation generation;
    skeleton_solver::stepped_solve_outcome outcome;
};
}
