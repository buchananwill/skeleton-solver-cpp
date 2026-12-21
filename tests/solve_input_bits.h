#pragma once

#include <gtest/gtest.h>

namespace skeleton_solver_demo
{
struct solve_input;
}

namespace skeleton_solver_tests
{
// Whether the two inputs are the same by the bits of every number, a NaN being equal to any NaN, and by every count,
// option and winding; the failure names the first place that differs.
[[nodiscard]] testing::AssertionResult have_same_input(skeleton_solver_demo::solve_input const& actual,
                                                       skeleton_solver_demo::solve_input const& expected);
}
