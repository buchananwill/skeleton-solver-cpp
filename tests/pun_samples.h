#pragma once

#include "pun_check.h"

#include <skeleton_solver/strong_value.h>

namespace skeleton_solver_tests
{
// The exemption the sample point stands for.
template <>
inline constexpr bool is_exempt<double, double> = true;

struct pun_sample_point
{
    double x;
    double y;
};

using pun_sample_first_role = skeleton_solver::strong_value<struct pun_sample_first_role_tag, int>;
using pun_sample_second_role = skeleton_solver::strong_value<struct pun_sample_second_role_tag, int>;
using pun_sample_third_role = skeleton_solver::strong_value<struct pun_sample_third_role_tag, int>;

struct pun_sample_two_roles
{
    pun_sample_first_role first;
    pun_sample_second_role second;
};

struct pun_sample_three_roles
{
    pun_sample_first_role first;
    pun_sample_second_role second;
    pun_sample_third_role third;
};

struct pun_sample_counts
{
    int count;
    int index;
};
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_tests::pun_sample_point, x, y);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_tests::pun_sample_two_roles, first, second);
