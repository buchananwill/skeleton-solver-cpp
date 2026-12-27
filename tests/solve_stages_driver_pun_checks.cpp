#include "pun_check.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"

#include <functional>

namespace skeleton_solver_tests::detail
{
template <typename Function>
struct function_signature;

template <typename Signature>
struct function_signature<std::function<Signature>>
{
    using type = Signature;
};
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::step_output, child_steps, failures, failure_sources);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_refusal_diagnostic));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_step_limit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::advance_steps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::accept_closed_faces));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::apply_step_limit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::drive_steps));
SKELETON_SOLVER_CHECK_PARAMETERS(
    skeleton_solver_tests::detail::function_signature<skeleton_solver::detail::step_observer>::type);
