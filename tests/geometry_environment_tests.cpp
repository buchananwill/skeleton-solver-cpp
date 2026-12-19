#include "fp_environment_scope.h"
#include "geometry_checks.h"
#include "geometry_environment.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "probe_result.h"
#include "refused_change.h"
#include "test_registry.h"

#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/solve_result.h>

#include <gtest/gtest.h>

#include <functional>
#include <optional>
#include <string>

namespace skeleton_solver_tests::detail
{
struct geometry_probe_result
{
    change_applied changed;
    environment_supported supported;
    std::optional<skeleton_solver::geometry_error> projectable;
};

[[nodiscard]] geometry_probe_result probe_geometry_after(std::function<bool()> const& change,
                                                         skeleton_solver::solve_result const& solved);
void add_environment_row(refused_change const& row);

void add_environment_rows()
{
    add_test("skeleton.geometry.stages.environment.default",
             [] { EXPECT_TRUE(skeleton_solver::detail::is_geometry_environment_supported()); });
    for (auto const& row : make_refused_changes())
    {
        add_environment_row(row);
    }
}

// The result is incomplete, so that the refusal names the environment only where the environment is checked first.
geometry_probe_result probe_geometry_after(std::function<bool()> const& change,
                                           skeleton_solver::solve_result const& solved)
{
    fp_environment_scope const scope;
    bool const changed = change();
    return {.changed = change_applied{changed},
            .supported = environment_supported{skeleton_solver::detail::is_geometry_environment_supported()},
            .projectable = skeleton_solver::detail::check_projectable(solved)};
}

void add_environment_row(refused_change const& row)
{
    add_test("skeleton.geometry.stages.environment." + std::string{row.name}, [apply = row.apply] {
        auto const solved = make_result(make_square_graph(), completeness::incomplete);
        auto const result = probe_geometry_after(apply, solved);
        EXPECT_TRUE(result.changed.value);
        EXPECT_FALSE(result.supported.value);
        expect_geometry_outcome(result.projectable,
                                skeleton_solver::geometry_error_kind::unsupported_floating_point_environment);
    });
}
}
