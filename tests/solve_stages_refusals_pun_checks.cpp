#include "collision_event.h"
#include "pun_check.h"
#include "solver_state.h"
#include "wall_time.h"
#include "whole_events.h"

#include <skeleton_solver/graph.h>

#include <tuple>
#include <type_traits>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::are_walls_antiparallel));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_merge_event));

// The checks above compare complete types only, and the headers forward-declare these; naming them here includes them.
static_assert(
    std::is_same_v<skeleton_solver_tests::parameters_of<decltype(skeleton_solver::detail::are_walls_antiparallel)>,
                   std::tuple<skeleton_solver::detail::solver_state const&, skeleton_solver::clockwise_parent_id,
                              skeleton_solver::widdershins_parent_id>>);
static_assert(std::is_same_v<skeleton_solver_tests::parameters_of<decltype(skeleton_solver::detail::is_merge_event)>,
                             std::tuple<skeleton_solver::detail::collision_event>>);
