#include "solver/src/geometry_environment.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/solve_skeleton.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <cstdio>
#include <variant>

// Prints whether the copy of solver/ as this host built it supports its floating-point environment.
int main()
{
    std::array<skeleton_solver::vector2, 4> const square{
        {{.x = 0.0, .y = 0.0}, {.x = 0.0, .y = 10.0}, {.x = 10.0, .y = 10.0}, {.x = 10.0, .y = 0.0}}};
    skeleton_solver::solve_outcome const outcome = skeleton_solver::solve_skeleton(square);
    bool const is_refused = std::holds_alternative<skeleton_solver::input_refusal>(outcome);
    if (is_refused
        && std::get<skeleton_solver::input_refusal>(outcome).kind
               != skeleton_solver::refusal_kind::unsupported_floating_point_environment)
    {
        std::puts("refused");
        return 1;
    }
    bool const is_supported = !is_refused && skeleton_solver::detail::is_geometry_environment_supported();
    std::puts(is_supported ? "supported" : "unsupported");
    return 0;
}
