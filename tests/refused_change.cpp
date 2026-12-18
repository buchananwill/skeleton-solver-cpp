#include "refused_change.h"

#include "fp_control_register.h"

#include <array>
#include <cfenv>
#include <cstdint>
#include <functional>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::function<bool()> make_rounding_change(int mode);
[[nodiscard]] std::function<bool()> make_control_bit_change(std::uint64_t bit);

std::array<refused_change, 5> make_refused_changes()
{
    return {{
        {.name = "upward", .apply = make_rounding_change(FE_UPWARD)},
        {.name = "downward", .apply = make_rounding_change(FE_DOWNWARD)},
        {.name = "toward_zero", .apply = make_rounding_change(FE_TOWARDZERO)},
        {.name = "flushed.ftz", .apply = make_control_bit_change(flush_results_bit)},
        {.name = "flushed.daz", .apply = flush_subnormal_inputs},
    }};
}

std::function<bool()> make_rounding_change(int mode)
{
    return [mode] { return std::fesetround(mode) == 0; };
}

std::function<bool()> make_control_bit_change(std::uint64_t bit)
{
    return [bit] { return set_control_bits(bit); };
}
}
