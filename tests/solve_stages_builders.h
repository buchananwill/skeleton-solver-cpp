#pragma once

#include "collision_event.h"
#include "solve_stages_hand_events.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <vector>

namespace skeleton_solver::detail
{
struct prepared_boundary;
struct solver_state;
struct step_input;
}

// The step inputs and states that stage rows of more than one file build.
namespace skeleton_solver_tests::detail
{
// A split to be planted: the event, whose target is the struck wall, and the segment it strikes.
struct hand_split
{
    hand_event event;
    skeleton_solver::detail::wavefront_segment segment;
};

[[nodiscard]] skeleton_solver::detail::step_input make_step_input(std::vector<int> const& numbers);
// The boundary's state with its first bisectors born.
[[nodiscard]] skeleton_solver::detail::solver_state
make_initialised_state(skeleton_solver::detail::prepared_boundary const& prepared);
// Planted as the instigator against itself, which the gathering asks as it asks every member.
void plant_split(skeleton_solver::detail::solver_state& state, hand_split split);
// Planted as the instigator against the target, replacing what the pair would be priced to.
void plant_merge(skeleton_solver::detail::solver_state& state, hand_event event);
[[nodiscard]] skeleton_solver::detail::wavefront_segment
make_square_segment(skeleton_solver::exterior_id wall, skeleton_solver::detail::segment_from_id from,
                    skeleton_solver::detail::segment_to_id to);
// The split's event, striking its segment.
[[nodiscard]] skeleton_solver::detail::collision_event make_split_event(hand_split split);
// A split by `instigator` of `segment`, whose wall is its target.
[[nodiscard]] skeleton_solver::detail::collision_event
make_member_split(hand_instigator instigator, skeleton_solver::detail::wavefront_segment segment);
}
