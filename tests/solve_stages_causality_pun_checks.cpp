#include "causality_check.h"
#include "causality_readers.h"
#include "pun_check.h"
#include "segment.h"
#include "solver_state.h"
#include "wall_time.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <span>
#include <tuple>
#include <type_traits>

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_wall_segment));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::distance_to_wall_line));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::inward_distance_from_wall));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_dating_wall));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::are_walls_antiparallel));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_causality_violations));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::read_weight_or_unit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::derive_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::derive_arrivals));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_arrival));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_travel));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_displacement));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_basis));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_wall_segments));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_slowest_weight));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_nearest_wall_distance));

// The checks above compare complete types only, and the headers forward-declare these; naming them here includes them.
static_assert(
    std::is_same_v<skeleton_solver_tests::parameters_of<decltype(skeleton_solver::detail::distance_to_wall_line)>,
                   std::tuple<skeleton_solver::graph const&, skeleton_solver::exterior_id, skeleton_solver::vector2>>);
static_assert(
    std::is_same_v<skeleton_solver_tests::parameters_of<decltype(skeleton_solver::detail::find_nearest_wall_distance)>,
                   std::tuple<std::span<skeleton_solver::detail::segment const>, skeleton_solver::vector2>>);
static_assert(
    std::is_same_v<skeleton_solver_tests::parameters_of<decltype(skeleton_solver::detail::are_walls_antiparallel)>,
                   std::tuple<skeleton_solver::detail::solver_state const&, skeleton_solver::clockwise_parent_id,
                              skeleton_solver::widdershins_parent_id>>);
