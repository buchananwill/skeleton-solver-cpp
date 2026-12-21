#include "geometry_checks.h"
#include "geometry_environment.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "probe_after.h"
#include "probe_result.h"
#include "refused_change.h"
#include "test_registry.h"

#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>

#include <gtest/gtest.h>

#include <functional>
#include <optional>
#include <string>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] bool apply_then_project(std::function<bool()> const& apply, skeleton_solver::solve_result const& solved,
                                      std::optional<skeleton_solver::geometry_error>& projectable);
void add_environment_row(refused_change const& row);

void add_environment_rows()
{
    add_test(std::string{environment_row_prefix} + "default",
             [] { EXPECT_TRUE(skeleton_solver::detail::is_geometry_environment_supported()); });
    for (auto const& row : make_refused_changes())
    {
        add_environment_row(row);
    }
}

bool apply_then_project(std::function<bool()> const& apply, skeleton_solver::solve_result const& solved,
                        std::optional<skeleton_solver::geometry_error>& projectable)
{
    bool const changed = apply();
    projectable = skeleton_solver::detail::check_projectable(solved);
    return changed;
}

void add_environment_row(refused_change const& row)
{
    add_test(std::string{environment_row_prefix} + std::string{row.name}, [apply = row.apply] {
        // Incomplete, so that the refusal names the environment only where the environment is checked first.
        skeleton_solver::solve_result const incomplete =
            make_result(make_exterior_square_graph(), completeness::incomplete);
        std::optional<skeleton_solver::geometry_error> projectable;
        probe_result const result = probe_after(
            [&apply, &incomplete, &projectable] { return apply_then_project(apply, incomplete, projectable); },
            probed_layer::geometry);
        EXPECT_TRUE(result.changed.value);
        EXPECT_FALSE(result.supported.value);
        expect_geometry_outcome(projectable,
                                skeleton_solver::geometry_error_kind::unsupported_floating_point_environment);
    });
}
}
