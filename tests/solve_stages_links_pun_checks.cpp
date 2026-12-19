#include "collision_event.h"
#include "orbit.h"
#include "pun_check.h"
#include "solver_state.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <functional>
#include <optional>

// find_orbit is a template, so its parameter list is checked through one instantiation.
using orbit_next =
    std::function<std::optional<skeleton_solver::detail::wavefront_member>(skeleton_solver::detail::wavefront_member)>;

// The checked lists take these types, which wavefront_links.h only forward-declares, and the check needs them complete.
static_assert(sizeof(skeleton_solver::detail::solver_state) > 0);
static_assert(sizeof(skeleton_solver::detail::colliding_edges) > 0);
static_assert(sizeof(skeleton_solver::detail::wavefront_segment) > 0);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_orbit<orbit_next>));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_initial_rings));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::retire_bisectors));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::are_neighbours));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_collapse_sides));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_face_closed));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_refused_by_neighbours));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_linked_segments));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_rings));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_rings_among));
