#include "solve_stages_split_calls.h"

#include "arrival.h"
#include "collision_event.h"
#include "exterior_graph.h"
#include "ray_intersection.h"
#include "solve_stages_colliding_pair.h"
#include "solve_stages_split_checks.h"
#include "solve_stages_split_states.h"
#include "solver_state.h"
#include "split_events.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::collision_target_id;
using skeleton_solver::detail::instigator_id;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_segment;

wavefront_segment make_strip_segment()
{
    return wavefront_segment{
        .wall = strike_wall, .from = segment_from_id{strike_from_end}, .to = segment_to_id{strike_to_end}};
}

expected_split make_strip_split(edge_id instigator, skeleton_solver::detail::arrival at,
                                skeleton_solver::vector2 position, skeleton_solver::detail::intersection_kind kind)
{
    return expected_split{
        .at = at,
        .position = position,
        .edges = make_colliding_pair(instigator_id{instigator}, collision_target_id{edge_id{strike_wall.value}}),
        .kind = kind,
        .struck = make_strip_segment()};
}

split_result split_via_bisector(solver_state const& state, edge_id instigator,
                                skeleton_solver::detail::ring_direction direction)
{
    return skeleton_solver::detail::make_split_via_bisector(
        state, make_colliding_pair(instigator_id{instigator}, collision_target_id{strike_to_end}), direction);
}

split_result split_from_wall(solver_state const& state, edge_id instigator)
{
    return skeleton_solver::detail::make_split_from_wall(state, instigator_id{instigator}, strike_wall);
}
}
