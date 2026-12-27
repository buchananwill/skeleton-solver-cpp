#include "solve_stages_builders.h"

#include "bisection.h"
#include "boundary.h"
#include "collision_event.h"
#include "layer.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_merge_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wavefront_segment;

step_input make_step_input(std::vector<int> const& numbers)
{
    return step_input{.members = make_edge_ids(numbers)};
}

solver_state make_initialised_state(prepared_boundary const& prepared)
{
    solver_state state = skeleton_solver::detail::make_solver_state(prepared);
    skeleton_solver::detail::initialise_wavefront(state);
    return state;
}

void plant_split(solver_state& state, hand_split split)
{
    state.memo.events.insert_or_assign({split.event.instigator.value, split.event.instigator.value},
                                       std::vector<skeleton_solver::detail::collision_event>{make_split_event(split)});
}

void plant_merge(solver_state& state, hand_event event)
{
    state.memo.events.insert_or_assign({event.instigator.value, event.target.value}, make_hand_events({event}));
}

step_result<std::vector<step_input>> handle_rings(solver_state& state, member_numbers const& members,
                                                  std::vector<ring_numbers> const& rings)
{
    return skeleton_solver::detail::handle_layer(state, make_step_input(members.value), make_rings(rings));
}

step_result<std::vector<step_input>> handle_driver_rings(solver_state& state, member_numbers const& members)
{
    step_input const input = make_step_input(members.value);
    return skeleton_solver::detail::handle_layer(state, input,
                                                 skeleton_solver::detail::find_rings(state, input.members));
}

wavefront_segment make_square_segment(skeleton_solver::exterior_id wall, skeleton_solver::detail::segment_from_id from,
                                      skeleton_solver::detail::segment_to_id to)
{
    return wavefront_segment{.wall = wall, .from = from, .to = to};
}

skeleton_solver::detail::collision_event make_split_event(hand_split split)
{
    std::vector<skeleton_solver::detail::collision_event> events = make_hand_events({split.event});
    events.front().struck_segment = split.segment;
    return events.front();
}

skeleton_solver::detail::collision_event make_member_split(hand_instigator instigator, wavefront_segment segment)
{
    return make_split_event({.event = {.instigator = instigator,
                                       .target = hand_target{segment.wall.value},
                                       .type = skeleton_solver::detail::collision_type::interior_against_exterior},
                             .segment = segment});
}
}
