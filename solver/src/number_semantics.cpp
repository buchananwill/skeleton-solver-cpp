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

enum class extremum { least, greatest };

[[nodiscard]] double choose_extremum(double first, double second, extremum wanted);
[[nodiscard]] double find_extremum(std::span<double const> values, extremum wanted);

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
    return choose_extremum(first, second, extremum::least);
}

double maximum(double first, double second)
{
    return choose_extremum(first, second, extremum::greatest);
}

double minimum_of(std::span<double const> values)
{
    return find_extremum(values, extremum::least);
}

double maximum_of(std::span<double const> values)
{
    return find_extremum(values, extremum::greatest);
}

double choose_extremum(double first, double second, extremum wanted)
{
    bool const either_is_nan = is_nan(first) || is_nan(second);
    if (either_is_nan)
    {
        return quiet_nan;
    }
    bool const wants_least = wanted == extremum::least;
    // Equal values differ at most in the sign of zero.
    if (first == second)
    {
        return has_sign_bit(first) == wants_least ? first : second;
    }
    bool const takes_first = wants_least ? first < second : first > second;
    return takes_first ? first : second;
}

double find_extremum(std::span<double const> values, extremum wanted)
{
    double found = wanted == extremum::least ? positive_infinity : -positive_infinity;
    for (auto const& value : values)
    {
        found = choose_extremum(found, value, wanted);
    }
    return found;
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
