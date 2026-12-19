#include "fp_environment.h"
#include "fp_environment_scope.h"
#include "probe_result.h"
#include "refused_change.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <functional>
#include <string>

namespace skeleton_solver_tests
{
namespace detail
{
probe_result probe_after(std::function<bool()> const& change);
void add_refused_test(refused_change const& row);
}

// These rows prove the probe itself, the lowest level that exercises it (CT.R1); the public entry points' refusal of
// the same changes is proven by the diff_06 rows of boundary_front_tests.cpp (CT.R14).
void add_fp_environment_tests()
{
    add_test("skeleton.fp_environment.default",
             [] { EXPECT_TRUE(skeleton_solver::detail::is_fp_environment_supported()); });

    for (auto const& row : detail::make_refused_changes())
    {
        detail::add_refused_test(row);
    }
}

namespace detail
{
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
