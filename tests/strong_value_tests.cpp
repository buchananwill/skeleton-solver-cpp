#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <concepts>

namespace skeleton_solver_tests
{
namespace detail
{
struct length_tag;
template <typename Value>
using length = skeleton_solver::strong_value<length_tag, Value>;
}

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
        EXPECT_FALSE(std::equality_comparable<detail::length<float>>);
        EXPECT_FALSE(std::equality_comparable<detail::length<double>>);
        EXPECT_FALSE(std::equality_comparable<detail::length<long double>>);
    });
}
}
