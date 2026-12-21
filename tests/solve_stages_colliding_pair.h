#pragma once

#include "wavefront_member.h"

namespace skeleton_solver::detail
{
struct colliding_edges;
}

namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::detail::colliding_edges
make_colliding_pair(skeleton_solver::detail::instigator_id instigator,
                    skeleton_solver::detail::collision_target_id target);
}
