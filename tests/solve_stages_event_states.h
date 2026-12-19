#pragma once

#include "collision_event.h"

#include <skeleton_solver/vector2.h>

#include <array>
#include <span>
#include <vector>

// The hand-written events of the order and coincidence rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
struct hand_event
{
    double distance{};
    skeleton_solver::vector2 position;
    int instigator{};
    int target{};
    skeleton_solver::detail::collision_type type{skeleton_solver::detail::collision_type::interior_pair};
    double weight{1.0};
};

// The arrival is the distance and the weight, and nothing else of the event is set.
[[nodiscard]] skeleton_solver::detail::collision_event make_hand_event(hand_event const& described);
[[nodiscard]] std::vector<skeleton_solver::detail::collision_event>
make_hand_events(std::vector<hand_event> const& described);
// Each event's two colliding edge ids, in the events' order.
[[nodiscard]] std::vector<std::array<int, 2>>
list_edge_pairs(std::span<skeleton_solver::detail::collision_event const> events);
}
