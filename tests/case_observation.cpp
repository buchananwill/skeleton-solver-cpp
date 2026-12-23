#include "case_observation.h"

#include "case_options.h"
#include "solve_pipeline.h"
#include "step_driver.h"

#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <skeleton_solver_oracle/case_record.h>
#include <span>

namespace skeleton_solver_tests::detail
{
skeleton_solver::solve_outcome observe_case(skeleton_solver_oracle::case_input const& input,
                                            skeleton_solver::detail::step_observer const& observer)
{
    return call_with_case_input(input, [&observer](std::span<skeleton_solver::vector2 const> outline,
                                                   skeleton_solver::solve_options const& options) {
        return skeleton_solver::detail::solve_observed(outline, options, observer);
    });
}
}
