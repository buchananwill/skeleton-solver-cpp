#include "diagnostic_queries.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "solved_listed_case.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_unwound_row(listed_case const& listed);
void check_unwound_row(listed_case const& listed);

void add_unwound_rows(std::vector<listed_case> const& listed)
{
    for (listed_case const& each : listed)
    {
        if (each.shape == case_shape::unwound)
        {
            add_unwound_row(each);
        }
    }
}

void add_unwound_row(listed_case const& listed)
{
    // The family's prefix is the row's feature.
    add_test("skeleton.single_loop.unwound." + listed.name.value, [listed] { check_unwound_row(listed); });
}

void check_unwound_row(listed_case const& listed)
{
    std::optional<solved_case> const solved = solve_listed_case(listed);
    if (!solved)
    {
        return;
    }
    skeleton_solver::solve_result const& result = solved->solve.result;
    EXPECT_FALSE(result.complete);
    EXPECT_TRUE(
        std::ranges::any_of(result.diagnostics, skeleton_solver::is_blocking, &skeleton_solver::diagnostic::kind));
    EXPECT_EQ(solved->solve.first_failed_snapshot.has_value(),
              has_diagnostic(result.diagnostics, skeleton_solver::diagnostic_kind::step_failure));
    if (solved->solve.first_failed_snapshot)
    {
        EXPECT_LT(*solved->solve.first_failed_snapshot, solved->solve.snapshots.size());
    }
}
}
