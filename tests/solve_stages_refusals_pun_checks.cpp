#include "collision_event.h"
#include "pun_check.h"
#include "whole_events.h"

#include <tuple>
#include <type_traits>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_merge_event));

// The check above compares complete types only, and the header forward-declares this; naming it here includes it.
static_assert(std::is_same_v<skeleton_solver_tests::parameters_of<decltype(skeleton_solver::detail::is_merge_event)>,
                             std::tuple<skeleton_solver::detail::collision_event>>);
