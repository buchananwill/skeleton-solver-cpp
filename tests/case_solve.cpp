#include "case_solve.h"

#include "case_options.h"

#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <skeleton_solver_oracle/case_record.h>
#include <span>

namespace skeleton_solver_tests
{
skeleton_solver::stepped_solve_outcome solve_case(skeleton_solver_oracle::case_input const& input)
{
    return detail::call_with_case_input(
        input, [](std::span<skeleton_solver::vector2 const> outline, skeleton_solver::solve_options const& options) {
            return skeleton_solver::solve_skeleton_stepped(outline, options);
        });
}
}
