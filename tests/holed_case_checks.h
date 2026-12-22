#pragma once

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
inline constexpr std::string_view holed_case = "cases/holed/holed_a_prime_the_chamfered_concentric_square.case";

// Holds `loops` to the outline and the hole that `holed_case` gives.
inline void expect_holed_loops(std::vector<std::vector<skeleton_solver::vector2>> const& loops)
{
    ASSERT_EQ(loops.size(), 2U);
    EXPECT_EQ(loops[0].size(), 5U);
    EXPECT_EQ(loops[1].size(), 4U);
    EXPECT_EQ(loops[1][2].x, 6.0);
    EXPECT_EQ(loops[1][2].y, 6.0);
}
}
