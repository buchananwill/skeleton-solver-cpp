#include "solve_stages_colliding_pair.h"

#include "collision_event.h"
#include "wavefront_member.h"

namespace skeleton_solver_tests::detail
{
skeleton_solver::detail::colliding_edges make_colliding_pair(skeleton_solver::detail::instigator_id instigator,
                                                             skeleton_solver::detail::collision_target_id target)
{
    return skeleton_solver::detail::colliding_edges{.instigator = instigator, .target = target};
}
}
