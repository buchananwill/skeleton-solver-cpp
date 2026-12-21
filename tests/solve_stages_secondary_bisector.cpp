#include "solve_stages_secondary_bisector.h"

#include "geometry_roles.h"
#include "solve_stages_checks.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>

namespace skeleton_solver_tests::detail
{
skeleton_solver::edge_id add_secondary_bisector(skeleton_solver::detail::solver_state& state,
                                                skeleton_solver::detail::ray_source source,
                                                skeleton_solver::detail::ray_basis basis)
{
    skeleton_solver::node_id const node = add_hand_node(state.graph, source.value);
    return add_hand_bisector(
        state, hand_bisector{.source = node,
                             .clockwise_parent = skeleton_solver::clockwise_parent_id{skeleton_solver::edge_id{0}},
                             .widdershins_parent = skeleton_solver::widdershins_parent_id{skeleton_solver::edge_id{3}},
                             .basis = basis.value});
}
}
