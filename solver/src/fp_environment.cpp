#include "fp_guard.h"

#include "fp_environment.h"

#include <limits>

namespace skeleton_solver::detail
{
bool rounds_to_nearest_even();
bool keeps_subnormals();
bool is_fusion_absent();

bool is_fp_environment_supported()
{
    bool const rounds = rounds_to_nearest_even();
    bool const keeps = keeps_subnormals();
    bool const unfused = is_fusion_absent();
    return rounds && keeps && unfused;
}

bool rounds_to_nearest_even()
{
    double const volatile one = 1.0;
    double const volatile half = 0x1p-53;
    double const volatile next = 1.0 + 0x1p-52;
    double const volatile below_tie_sum = one + half;
    double const volatile at_tie_sum = next + half;
    return below_tie_sum == 1.0 && at_tie_sum == 1.0 + 0x1p-51;
}

bool keeps_subnormals()
{
    double const volatile smallest_normal = (std::numeric_limits<double>::min)();
    double const volatile one_half = 0.5;
    double const volatile halved = smallest_normal * one_half;
    return halved > 0.0;
}

bool is_fusion_absent()
{
    double const volatile x = 1.0 + 0x1p-30;
    double const volatile y = 1.0 + 0x1p-29;
    double const ax = x;
    double const bx = x;
    double const ay = y;
    double const by = y;
    return ax * by - ay * bx == 0.0;
}
}

#include "fp_guard_end.h"
