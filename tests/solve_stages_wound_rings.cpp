#include "solve_stages_wound_rings.h"

#include "solve_stages_checks.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_ring;

std::vector<vector2> make_wound_rectangle(vector2 low, high_corner high, corner_order order)
{
    vector2 const top = high.value;
    if (order == corner_order::clockwise)
    {
        return {low, point(low.x, top.y), top, point(top.x, low.y)};
    }
    return {low, point(top.x, low.y), top, point(low.x, top.y)};
}

wavefront_ring add_travelling_members(solver_state& state, std::vector<travelling_member> const& members)
{
    wavefront_ring ring;
    for (travelling_member const& member : members)
    {
        ring.value.push_back(add_hand_bisector(
            state, hand_bisector{.source = add_hand_node(state.graph, member.from),
                                 .clockwise_parent = skeleton_solver::clockwise_parent_id{member.wall},
                                 .widdershins_parent = skeleton_solver::widdershins_parent_id{member.wall},
                                 .basis = member.basis.value}));
    }
    return ring;
}
}
