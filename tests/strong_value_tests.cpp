#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <concepts>

namespace skeleton_solver_tests
{
void add_strong_value_tests()
{
    add_test("skeleton.strong_value.equality.compares", [] {
        using sample_id = skeleton_solver::strong_value<struct sample_id_tag, int>;
        sample_id const first{1};
        sample_id const same{1};
        sample_id const other{2};
        EXPECT_TRUE(first == same);
        EXPECT_FALSE(first == other);
    });
    add_test("skeleton.strong_value.equality.floating_point_absent", [] {
        using single_length = skeleton_solver::strong_value<struct single_length_tag, float>;
        using double_length = skeleton_solver::strong_value<struct double_length_tag, double>;
        using extended_length = skeleton_solver::strong_value<struct extended_length_tag, long double>;
        EXPECT_FALSE(std::equality_comparable<single_length>);
        EXPECT_FALSE(std::equality_comparable<double_length>);
        EXPECT_FALSE(std::equality_comparable<extended_length>);
    });
}
}
