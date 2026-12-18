#include "fp_environment.h"
#include "fp_environment_scope.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <cfenv>
#include <functional>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
namespace detail
{
struct probe_result
{
    bool changed{};
    bool supported{};
};

struct rounding_row
{
    std::string_view name;
    int mode{};
};

probe_result probe_after(std::function<bool()> const& change);
void add_rounding_test(rounding_row row);
void add_flushed_test();
}

void add_fp_environment_tests()
{
    add_test("skeleton.fp_environment.default",
             [] { EXPECT_TRUE(skeleton_solver::detail::is_fp_environment_supported()); });

    std::array<detail::rounding_row, 3> const rounding_rows{{
        {.name = "upward", .mode = FE_UPWARD},
        {.name = "downward", .mode = FE_DOWNWARD},
        {.name = "toward_zero", .mode = FE_TOWARDZERO},
    }};
    for (auto const& row : rounding_rows)
    {
        detail::add_rounding_test(row);
    }
    detail::add_flushed_test();
}

namespace detail
{
probe_result probe_after(std::function<bool()> const& change)
{
    fp_environment_scope const scope;
    bool const changed = change();
    return {.changed = changed, .supported = skeleton_solver::detail::is_fp_environment_supported()};
}

void add_rounding_test(rounding_row row)
{
    add_test("skeleton.fp_environment." + std::string{row.name}, [mode = row.mode] {
        auto const result = probe_after([mode] { return std::fesetround(mode) == 0; });
        EXPECT_TRUE(result.changed);
        EXPECT_FALSE(result.supported);
    });
}

void add_flushed_test()
{
    add_test("skeleton.fp_environment.flushed", [] {
        auto const result = probe_after([] {
            write_control_register(read_control_register() | flush_to_zero_bits());
            return (read_control_register() & flush_to_zero_bits()) == flush_to_zero_bits();
        });
        EXPECT_TRUE(result.changed);
        EXPECT_FALSE(result.supported);
    });
}
}
}
