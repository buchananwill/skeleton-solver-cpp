#include "refused_change.h"

#include "fp_control_register.h"

#include <array>
#include <cfenv>
#include <cstdint>
#include <functional>
#include <string_view>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] refused_change make_function_row(std::string_view name, std::function<bool()> const& apply);
[[nodiscard]] refused_change make_rounding_row(std::string_view name, int mode);
[[nodiscard]] refused_change make_control_bit_row(std::string_view name, std::uint64_t bit);

std::array<refused_change, 5> make_refused_changes()
{
    return {{
        make_rounding_row("upward", FE_UPWARD),
        make_rounding_row("downward", FE_DOWNWARD),
        make_rounding_row("toward_zero", FE_TOWARDZERO),
        make_control_bit_row("flushed.ftz", flush_results_bit),
        make_function_row("flushed.daz", flush_subnormal_inputs),
    }};
}

refused_change make_function_row(std::string_view name, std::function<bool()> const& apply)
{
    return {.name = name, .apply = apply};
}

refused_change make_rounding_row(std::string_view name, int mode)
{
    return {.name = name, .apply = [mode] { return std::fesetround(mode) == 0; }};
}

refused_change make_control_bit_row(std::string_view name, std::uint64_t bit)
{
    return {.name = name, .apply = [bit] { return set_control_bits(bit); }};
}
}
