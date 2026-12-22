#pragma once

#include "same_bits.h"

#include <gtest/gtest.h>

namespace skeleton_solver_tests::detail
{
template <typename Point>
void check_same_point(Point actual, Point expected)
{
    EXPECT_TRUE(have_same_bits("x", "expected x", actual.x, expected.x));
    EXPECT_TRUE(have_same_bits("y", "expected y", actual.y, expected.y));
}
}
