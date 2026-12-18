#pragma once

#include "pun_check.h"

namespace skeleton_solver_tests
{
struct pun_sample_point
{
    double x;
    double y;
};

template <>
inline constexpr bool is_exempt<pun_sample_point, 0, 1> = true;

template <>
inline constexpr bool is_exempt<pun_sample_point, 1, 0> = true;
}
