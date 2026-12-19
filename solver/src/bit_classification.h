#pragma once

#include "tolerance_constants.h"

#include <bit>
#include <cstdint>

namespace skeleton_solver::detail
{
// Reads the bits and does no floating-point arithmetic, so a host's mode cannot delete it (numeric decision 26).
[[nodiscard]] inline bool has_nan_bits(double value)
{
    constexpr std::uint64_t magnitude_mask = 0x7fffffffffffffff;
    return (std::bit_cast<std::uint64_t>(value) & magnitude_mask) > std::bit_cast<std::uint64_t>(positive_infinity);
}
}
