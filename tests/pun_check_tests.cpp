#include "pun_check.h"
#include "pun_sample_point.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <tuple>
#include <type_traits>

namespace skeleton_solver_tests
{
SKELETON_SOLVER_CHECK_FIELDS(pun_sample_point, x, y);

void add_pun_check_tests()
{
    struct aggregate_id
    {
        int value;
    };
    struct other_aggregate_id
    {
        int value;
    };
    struct unexempted_owner;
    using first_role = skeleton_solver::strong_value<struct first_role_tag, int>;
    using second_role = skeleton_solver::strong_value<struct second_role_tag, int>;
    struct strong_owner
    {
        first_role first;
        second_role second;
    };
    SKELETON_SOLVER_CHECK_FIELDS(strong_owner, first, second);

    add_test("skeleton.pun_check.aggregate_wrapper.pun", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<aggregate_id, int>>();
        EXPECT_FALSE(is_clear);
    });
    add_test("skeleton.pun_check.aggregate_wrapper.distinct_wrappers", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<aggregate_id, other_aggregate_id>>();
        EXPECT_TRUE(is_clear);
    });
    add_test("skeleton.pun_check.optional.pun", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<int, std::optional<int>>>();
        EXPECT_FALSE(is_clear);
    });
    add_test("skeleton.pun_check.optional.distinct_kinds", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<std::optional<int>, std::string>>();
        EXPECT_TRUE(is_clear);
    });
    add_test("skeleton.pun_check.strong_value.same_role", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<first_role, first_role>>();
        EXPECT_FALSE(is_clear);
    });
    add_test("skeleton.pun_check.strong_value.distinct_roles", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<first_role, second_role>>();
        EXPECT_TRUE(is_clear);
    });
    add_test("skeleton.pun_check.strong_value.beside_raw_scalar", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<first_role, int>>();
        EXPECT_TRUE(is_clear);
    });
    add_test("skeleton.pun_check.exempt_point.exempted", [] {
        bool const is_clear = check_all_pairs<pun_sample_point, std::tuple<double, double>>();
        EXPECT_TRUE(is_clear);
    });
    add_test("skeleton.pun_check.exempt_point.unexempted", [] {
        bool const is_clear = check_all_pairs<unexempted_owner, std::tuple<double, double>>();
        EXPECT_FALSE(is_clear);
    });
    add_test("skeleton.pun_check.parameters.pun", [] {
        using parameters = decltype(detail::parameter_tuple(std::type_identity<void(int, int)>{}));
        bool const is_clear = check_all_pairs<unexempted_owner, parameters>();
        EXPECT_FALSE(is_clear);
    });
    add_test("skeleton.pun_check.parameters.distinct_roles", [] {
        using parameters = decltype(detail::parameter_tuple(std::type_identity<void(first_role, second_role)>{}));
        bool const is_clear = check_all_pairs<unexempted_owner, parameters>();
        EXPECT_TRUE(is_clear);
    });
}
}
