#pragma once

#include "collision_event.h"

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <span>
#include <vector>

// The hand-written events of the order and coincidence rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using edge_pair = std::array<int, 2>; // instigator, target
using hand_distance = skeleton_solver::strong_value<struct hand_distance_tag, double>;
using hand_instigator = skeleton_solver::strong_value<struct hand_instigator_tag, int>;
using hand_target = skeleton_solver::strong_value<struct hand_target_tag, int>;
using hand_weight = skeleton_solver::strong_value<struct hand_weight_tag, double>;

struct hand_event
{
    hand_distance distance{};
    skeleton_solver::vector2 position{};
    hand_instigator instigator{};
    hand_target target{};
    skeleton_solver::detail::collision_type type{skeleton_solver::detail::collision_type::interior_pair};
    hand_weight weight{1.0};
};

// The intersection and the struck segment of each event are left unset.
[[nodiscard]] std::vector<skeleton_solver::detail::collision_event>
make_hand_events(std::vector<hand_event> const& described);
[[nodiscard]] std::vector<edge_pair> list_edge_pairs(std::span<skeleton_solver::detail::collision_event const> events);
}
