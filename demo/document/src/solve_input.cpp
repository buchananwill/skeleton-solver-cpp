#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_demo
{
solve_input make_starting_input()
{
    return solve_input{.loops = {input_loop{.vertices = {{.x = 0, .y = 0},
                                                         {.x = 0, .y = 800},
                                                         {.x = 400, .y = 800},
                                                         {.x = 400, .y = 400},
                                                         {.x = 800, .y = 400},
                                                         {.x = 800, .y = 0}},
                                            .weights = {}}},
                       .perceptual_floor = std::nullopt,
                       .noise_floor = std::nullopt,
                       .winding = skeleton_solver::winding_policy::normalise};
}
}
