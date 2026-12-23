#include "repeated_solve.h"

#include "case_solve.h"
#include "solve_outcome_bits.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <skeleton_solver_oracle/case_record.h>

namespace skeleton_solver_tests::detail
{
void expect_identical_second_solve(skeleton_solver_oracle::case_input const& input,
                                   skeleton_solver::stepped_solve_outcome const& first)
{
    SCOPED_TRACE("a second solve");
    EXPECT_EQ(list_outcome_bits(solve_case(input)), list_outcome_bits(first));
}
}
