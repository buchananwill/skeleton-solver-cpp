#include "outcome_checks.h"

#include "default_floor.h"
#include "solve_invariants.h"

#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
void expect_identical(skeleton_solver::stepped_solve_outcome const& actual,
                      skeleton_solver::stepped_solve_outcome const& expected)
{
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(
                  actual, skeleton_solver_oracle::case_record{.input = {}, .outcome = expected}),
              std::vector<std::string>{});
}

void expect_sound(skeleton_solver::solve_result const& result)
{
    EXPECT_EQ(find_unsoundness(result, default_floor), std::vector<std::string>{});
}

void expect_sound_where_complete(skeleton_solver::stepped_solve_outcome const& outcome)
{
    auto const* const solved = std::get_if<skeleton_solver::stepped_solve_result>(&outcome);
    bool const is_complete = solved != nullptr && solved->result.complete;
    if (is_complete)
    {
        expect_sound(solved->result);
    }
}
}
