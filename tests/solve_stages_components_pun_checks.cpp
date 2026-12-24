#include "pun_check.h"
#include "ring_components.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <vector>

// SSC.D551 exempts ring_component's outer ring beside its list of inner rings, which a lone ring list-initialises.
namespace skeleton_solver_tests
{
template <>
inline constexpr bool
    is_exempt<skeleton_solver::detail::wavefront_ring, std::vector<skeleton_solver::detail::wavefront_ring>> = true;
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::layer_reading, time, newborn);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::ring_area, polygon, area, is_degenerate);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::ring_component, outer, inner);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_wavefront_vertex));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_ring_polygon));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::measure_ring_area));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_ring_components));
