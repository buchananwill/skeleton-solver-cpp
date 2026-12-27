#include "fp_guard.h"

#include "same_value_zero_key.h"

#include "bit_classification.h"
#include "tolerance_constants.h"

#include <bit>
#include <cstdint>

namespace skeleton_solver::detail
{
std::uint64_t make_same_value_zero_key(double value)
{
    if (has_nan_bits(value))
    {
        return std::bit_cast<std::uint64_t>(quiet_nan);
    }
    return value == 0 ? std::uint64_t{0} : std::bit_cast<std::uint64_t>(value);
}
}

#include "fp_guard_end.h"
