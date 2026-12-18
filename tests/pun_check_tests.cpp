#include "pun_check.h"
#include "pun_expectation.h"
#include "pun_samples.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>

namespace skeleton_solver_tests
{
template <>
inline constexpr bool is_exempt<std::optional<int>, std::optional<std::int64_t>> = true;

namespace detail
{
std::string pun_row_name(std::string_view subject, pun_expectation expected);

template <typename Fields>
void add_pun_row(std::string_view subject, pun_expectation expected);
}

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

    detail::add_pun_row<std::tuple<aggregate_id, int>>("aggregate_wrapper", pun_expectation::pun);
    detail::add_pun_row<std::tuple<aggregate_id, other_aggregate_id>>("aggregate_wrapper", pun_expectation::clear);
    detail::add_pun_row<std::tuple<int, std::optional<int>>>("optional", pun_expectation::pun);
    detail::add_pun_row<std::tuple<std::optional<int>, std::string>>("optional", pun_expectation::clear);
    detail::add_pun_row<std::tuple<pun_sample_first_role, pun_sample_first_role>>("strong_value", pun_expectation::pun);
    detail::add_pun_row<std::tuple<pun_sample_first_role, pun_sample_second_role>>("strong_value",
                                                                                   pun_expectation::clear);
    detail::add_pun_row<std::tuple<pun_sample_first_role, int>>("strong_value_beside_scalar", pun_expectation::clear);
    detail::add_pun_row<std::tuple<double, double>>("point_exemption", pun_expectation::clear);
    detail::add_pun_row<std::tuple<float, float>>("unexempted_scalars", pun_expectation::pun);
    detail::add_pun_row<std::tuple<std::optional<int>, std::optional<std::int64_t>>>("one_direction_exemption",
                                                                                     pun_expectation::pun);
    detail::add_pun_row<parameters_of<void(int, int)>>("parameters", pun_expectation::pun);
    detail::add_pun_row<parameters_of<void(pun_sample_first_role, pun_sample_second_role)>>("parameters",
                                                                                            pun_expectation::clear);
}

namespace detail
{
template <typename Fields>
void add_pun_row(std::string_view subject, pun_expectation expected)
{
    bool const is_clear = are_all_pairs_clear<Fields>();
    add_test(detail::pun_row_name(subject, expected), [is_clear, expected] {
        bool const wants_clear = expected == pun_expectation::clear;
        EXPECT_EQ(is_clear, wants_clear);
    });
}

std::string pun_row_name(std::string_view subject, pun_expectation expected)
{
    std::string name{"skeleton.pun_check."};
    name.append(subject);
    name.append(expected == pun_expectation::clear ? ".clear" : ".pun");
    return name;
}
}
}
