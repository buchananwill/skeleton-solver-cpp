#pragma once

#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <vector>

namespace skeleton_solver_demo
{
struct scene
{
    std::vector<std::vector<skeleton_solver::vector2>> loops; // as the caller gave them, 0 the outline
    skeleton_solver::stepped_solve_outcome outcome;
};
}
