#pragma once

#include "tolerance_constants.h"

#include <bit>
#include <cstdint>

namespace skeleton_solver::detail
{
inline constexpr std::uint64_t sign_bit = 0x8000000000000000;

// `is_nan` inline, as its two out-of-line calls took a third of the slow hypotenuse's time; it reads the bits, so a
// host's mode cannot delete it.
[[nodiscard]] inline bool has_nan_bits(double value)
{
    return (std::bit_cast<std::uint64_t>(value) & ~sign_bit) > std::bit_cast<std::uint64_t>(positive_infinity);
}

// Not `std::signbit`, which was an out-of-line call on Windows (SSC.F130).
[[nodiscard]] inline bool has_sign_bit(double value)
{
    return (std::bit_cast<std::uint64_t>(value) & sign_bit) != 0;
}
}
