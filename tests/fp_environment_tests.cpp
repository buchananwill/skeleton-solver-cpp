#include "fp_control_register.h"
#include "fp_environment.h"
#include "fp_environment_scope.h"
#include "probe_result.h"
#include "refused_change.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <cfenv>
#include <cstdint>
#include <functional>
#include <string>

namespace skeleton_solver_tests
{
namespace detail
{
std::function<bool()> set_rounding(int mode);
std::function<bool()> set_control_bit(std::uint64_t bit);
std::function<bool()> set_input_flush();
probe_result probe_after(std::function<bool()> const& change);
void add_refused_test(refused_change const& row);
}

void add_fp_environment_tests()
{
    // The check has no public caller yet: ISSUE-environment-check-no-public-path.md.
    add_test("skeleton.fp_environment.default",
             [] { EXPECT_TRUE(skeleton_solver::detail::is_fp_environment_supported()); });

    std::array<refused_change, 5> const refused_changes{{
        {.name = "upward", .apply = detail::set_rounding(FE_UPWARD)},
        {.name = "downward", .apply = detail::set_rounding(FE_DOWNWARD)},
        {.name = "toward_zero", .apply = detail::set_rounding(FE_TOWARDZERO)},
        {.name = "flushed.ftz", .apply = detail::set_control_bit(flush_results_bit)},
        {.name = "flushed.daz", .apply = detail::set_input_flush()},
    }};
    for (auto const& row : refused_changes)
    {
        detail::add_refused_test(row);
    }
}

namespace detail
{
std::function<bool()> set_rounding(int mode)
{
    return [mode] { return std::fesetround(mode) == 0; };
}

std::function<bool()> set_control_bit(std::uint64_t bit)
{
    return [bit] {
        write_control_register(read_control_register() | bit);
        return (read_control_register() & bit) == bit;
    };
}

std::function<bool()> set_input_flush()
{
    return [] { return set_control_bit(zero_subnormal_inputs_bit)() || set_control_bit(input_flush_fallback_bit)(); };
}

probe_result probe_after(std::function<bool()> const& change)
{
    fp_environment_scope const scope;
    bool const changed = change();
    return {.changed = change_applied{changed},
            .supported = environment_supported{skeleton_solver::detail::is_fp_environment_supported()}};
}

void add_refused_test(refused_change const& row)
{
    add_test("skeleton.fp_environment." + std::string{row.name}, [apply = row.apply] {
        auto const result = probe_after(apply);
        EXPECT_TRUE(result.changed.value);
        EXPECT_FALSE(result.supported.value);
    });
}
}
}
