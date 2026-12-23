#include "outcome_checks.h"

#include "default_floor.h"
#include "solve_invariants.h"
#include "solve_outcome_bits.h"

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

void expect_identical_bits(skeleton_solver::stepped_solve_outcome const& actual,
                           skeleton_solver::stepped_solve_outcome const& expected)
{
    EXPECT_EQ(list_outcome_bits(actual), list_outcome_bits(expected));
}

void expect_sound(skeleton_solver::solve_result const& result)
{
    EXPECT_EQ(find_unsoundness(result, default_floor), std::vector<std::string>{});
}

void expect_sound_where_complete(skeleton_solver::stepped_solve_outcome const& outcome)
{
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        skeleton_solver::solve_result const& result = std::get<skeleton_solver::stepped_solve_result>(outcome).result;
        if (result.complete)
        {
            expect_sound(result);
        }
    }
}
}
