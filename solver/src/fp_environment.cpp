#include "fp_guard.h"

#include "fp_environment.h"

#include <cstdint>
#include <cstring>
#include <limits>

namespace skeleton_solver::detail
{
bool rounds_to_nearest_even();
bool keeps_subnormals();
bool has_any_bit_set(double value);
bool reads_subnormals();
bool avoids_fusion();

bool is_fp_environment_supported()
{
    return rounds_to_nearest_even() && keeps_subnormals() && reads_subnormals() && avoids_fusion();
}

bool rounds_to_nearest_even()
{
    double const volatile one = 1.0;
    double const volatile half = 0x1p-53;
    double const volatile next = 1.0 + 0x1p-52;
    double const volatile sum_rounded_down = one + half;
    double const volatile sum_rounded_up = next + half;
    return sum_rounded_down == 1.0 && sum_rounded_up == 1.0 + 0x1p-51;
}

bool keeps_subnormals()
{
    double const volatile smallest_normal = (std::numeric_limits<double>::min)();
    double const volatile one_half = 0.5;
    double const volatile halved = smallest_normal * one_half;
    // Tested as bits and not compared, so that this probe judges flushed results alone and not flushed inputs.
    return has_any_bit_set(halved);
}

bool has_any_bit_set(double value)
{
    // std::memcpy, because std::bit_cast is a template, whose code can escape the floating-point guard.
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits != 0;
}

bool reads_subnormals()
{
    double const volatile smallest_subnormal = std::numeric_limits<double>::denorm_min();
    double const volatile scale = 0x1p60;
    double const volatile scaled = smallest_subnormal * scale;
    return scaled > 0.0;
}

bool avoids_fusion()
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
