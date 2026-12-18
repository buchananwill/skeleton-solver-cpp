#include "fp_guard.h"

#include "binary_exponent.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iterator>

namespace skeleton_solver::detail
{
// A run of binades that share one rounding threshold, named by its last unbiased exponent.
struct exponent_run
{
    int last_exponent{};
    std::uint64_t low_digits{}; // of the threshold's fraction
};

inline constexpr int fraction_bits = 52;
inline constexpr int exponent_bias = 1023;
inline constexpr std::uint64_t exponent_mask = 0x7ff;
inline constexpr std::uint64_t fraction_mask = (std::uint64_t{1} << fraction_bits) - 1;
inline constexpr std::uint64_t threshold_high_digits = 0x6a09e667f3000; // shared by every threshold

// A threshold is the first fraction in a binade whose log2 rounds up, as the pinned runtime evaluates it.
inline constexpr std::array<exponent_run, 19> exponent_runs{{
    {.last_exponent = -513, .low_digits = 0xad2}, {.last_exponent = -257, .low_digits = 0xb50},
    {.last_exponent = -129, .low_digits = 0xb8e}, {.last_exponent = -65, .low_digits = 0xbae},
    {.last_exponent = -33, .low_digits = 0xbbd},  {.last_exponent = -17, .low_digits = 0xbc5},
    {.last_exponent = -9, .low_digits = 0xbc9},   {.last_exponent = -5, .low_digits = 0xbcb},
    {.last_exponent = -3, .low_digits = 0xbcc},   {.last_exponent = 1, .low_digits = 0xbcd},
    {.last_exponent = 3, .low_digits = 0xbcc},    {.last_exponent = 7, .low_digits = 0xbcb},
    {.last_exponent = 15, .low_digits = 0xbc9},   {.last_exponent = 31, .low_digits = 0xbc5},
    {.last_exponent = 63, .low_digits = 0xbbd},   {.last_exponent = 127, .low_digits = 0xbae},
    {.last_exponent = 255, .low_digits = 0xb8e},  {.last_exponent = 511, .low_digits = 0xb50},
    {.last_exponent = 1023, .low_digits = 0xad2},
}};

int nearest_exponent(double side)
{
    auto const bits = std::bit_cast<std::uint64_t>(side);
    int const exponent = static_cast<int>((bits >> fraction_bits) & exponent_mask) - exponent_bias;
    // The last run is left out of the search, so that an exponent past it still finds a run.
    std::uint64_t const low_digits = std::ranges::lower_bound(exponent_runs.begin(), std::prev(exponent_runs.end()),
                                                              exponent, {}, &exponent_run::last_exponent)
                                         ->low_digits;
    bool const rounds_up = (bits & fraction_mask) >= (threshold_high_digits | low_digits);
    return rounds_up ? exponent + 1 : exponent;
}

double power_of_two(int exponent)
{
    // Unsigned, so that an exponent outside the domain wraps instead of overflowing.
    std::uint64_t const biased = static_cast<std::uint64_t>(exponent) + static_cast<std::uint64_t>(exponent_bias);
    return std::bit_cast<double>(biased << fraction_bits);
}
}

#include "fp_guard_end.h"
