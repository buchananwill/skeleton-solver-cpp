#include "interactive_demo_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_tests::detail
{
void check_starting_input();

void add_starting_input_rows()
{
    add_test("skeleton.interactive_demo.starting_input.the_l", check_starting_input);
}

// SSC.D201's L, in screen-pixel units, clockwise with y up.
void check_starting_input()
{
    skeleton_solver_demo::solve_input const expected{.loops = {{.vertices = {{.x = 0, .y = 0},
                                                                             {.x = 0, .y = 800},
                                                                             {.x = 400, .y = 800},
                                                                             {.x = 400, .y = 400},
                                                                             {.x = 800, .y = 400},
                                                                             {.x = 800, .y = 0}},
                                                                .weights = {}}},
                                                     .perceptual_floor = std::nullopt,
                                                     .noise_floor = std::nullopt,
                                                     .winding = skeleton_solver::winding_policy::normalise};
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::make_starting_input(), expected));
}
}
