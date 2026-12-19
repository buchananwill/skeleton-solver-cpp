#include "refused_change.h"

#include "fp_control_register.h"

#include <array>
#include <cfenv>
#include <cstdint>
#include <string_view>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] refused_change make_rounding_row(std::string_view name, int mode);
[[nodiscard]] refused_change make_control_bit_row(std::string_view name, std::uint64_t bit);
[[nodiscard]] refused_change make_flush_inputs_row(std::string_view name);

std::array<refused_change, 5> make_refused_changes()
{
    return {{
        make_rounding_row("upward", FE_UPWARD),
        make_rounding_row("downward", FE_DOWNWARD),
        make_rounding_row("toward_zero", FE_TOWARDZERO),
        make_control_bit_row("flushed.ftz", flush_results_bit),
        make_flush_inputs_row("flushed.daz"),
    }};
}

refused_change make_rounding_row(std::string_view name, int mode)
{
    return {.name = name, .apply = [mode] { return std::fesetround(mode) == 0; }};
}

refused_change make_control_bit_row(std::string_view name, std::uint64_t bit)
{
    return {.name = name, .apply = [bit] { return set_control_bits(bit); }};
}

refused_change make_flush_inputs_row(std::string_view name)
{
    return {.name = name, .apply = flush_subnormal_inputs};
}
}
