#include "pun_check.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"

#include <span>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::step_output, child_steps, failures);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_refusal_diagnostic));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_step_limit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::advance_steps));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::accept_closed_faces));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::drive_steps));
// step_observer's parameters, as the alias itself has no signature to name.
SKELETON_SOLVER_CHECK_PARAMETERS(void(skeleton_solver::detail::solver_state const&,
                                      std::span<skeleton_solver::detail::step_input const>,
                                      std::span<skeleton_solver::detail::step_failure_kind const>));
