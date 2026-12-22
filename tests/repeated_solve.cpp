#include "repeated_solve.h"

#include "case_solve.h"
#include "finding_lines.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>

namespace skeleton_solver_tests::detail
{
void expect_identical_second_solve(skeleton_solver_oracle::case_input const& input,
                                   skeleton_solver::stepped_solve_outcome const& first)
{
    skeleton_solver_oracle::case_record const expected{.input = input, .outcome = first};
    expect_no_findings(skeleton_solver_oracle::find_outcome_differences(solve_case(input), expected), "a second solve");
}
}
