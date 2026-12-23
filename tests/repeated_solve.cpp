#include "repeated_solve.h"

#include "case_solve.h"
#include "outcome_checks.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <skeleton_solver_oracle/case_record.h>

namespace skeleton_solver_tests::detail
{
void expect_identical_second_solve(skeleton_solver_oracle::case_input const& input,
                                   skeleton_solver::stepped_solve_outcome const& first)
{
    SCOPED_TRACE("a second solve");
    expect_identical_bits(solve_case(input), first);
}
}
