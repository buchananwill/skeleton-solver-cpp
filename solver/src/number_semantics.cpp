#include "fp_guard.h"

#include "number_semantics.h"

#include "tolerance_constants.h"

#include <bit>
#include <cstdint>
#include <span>

namespace skeleton_solver::detail
{
// Classification reads the bits, because a host's mode can delete a comparison that asks for a NaN.
[[nodiscard]] std::uint64_t get_magnitude_bits(double value);
[[nodiscard]] bool has_sign_bit(double value);

inline constexpr std::uint64_t sign_bit = 0x8000000000000000;

bool is_nan(double value)
{
    return get_magnitude_bits(value) > std::bit_cast<std::uint64_t>(positive_infinity);
}

bool is_finite(double value)
{
    return get_magnitude_bits(value) < std::bit_cast<std::uint64_t>(positive_infinity);
}

bool is_truthy(double value)
{
    return get_magnitude_bits(value) != 0 && !is_nan(value);
}

double minimum(double first, double second)
{
    if (is_nan(first) || is_nan(second))
    {
        return quiet_nan;
    }
    // Equal values differ at most in the sign of zero.
    if (first == second)
    {
        return has_sign_bit(first) ? first : second;
    }
    return first < second ? first : second;
}

double maximum(double first, double second)
{
    if (is_nan(first) || is_nan(second))
    {
        return quiet_nan;
    }
    if (first == second)
    {
        return has_sign_bit(first) ? second : first;
    }
    return first > second ? first : second;
}

double minimum_of(std::span<double const> values)
{
    double least = positive_infinity;
    for (double const value : values)
    {
        least = minimum(least, value);
    }
    return least;
}

double maximum_of(std::span<double const> values)
{
    double greatest = -positive_infinity;
    for (double const value : values)
    {
        greatest = maximum(greatest, value);
    }
    return greatest;
}

std::uint64_t get_magnitude_bits(double value)
{
    return std::bit_cast<std::uint64_t>(value) & ~sign_bit;
}

bool has_sign_bit(double value)
{
    return (std::bit_cast<std::uint64_t>(value) & sign_bit) != 0;
}
}

#include "fp_guard_end.h"
