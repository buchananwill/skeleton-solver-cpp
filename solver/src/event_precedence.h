#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"

#include <cstddef>
#include <span>
#include <vector>

// event-order.ts, the precedence within one arrival moment.
namespace skeleton_solver::detail
{
struct collision_event;
struct solver_state;

// How far an event's meeting point lies along one bisector that it lies on.
struct bisector_distance
{
    edge_id bisector;
    double distance{};
};

// nearerAlongSharedBisector's readings, one list for each event
[[nodiscard]] std::vector<std::vector<bisector_distance>> read_distance_table(solver_state const& state,
                                                                              std::span<collision_event const> events);
// inPrecedenceOrder: `group` holds event indices, and `distances` is the table of all the events
[[nodiscard]] std::vector<std::size_t>
order_by_precedence_in_group(std::span<std::size_t const> group,
                             std::span<std::vector<bisector_distance> const> distances, perceptual_floor_length floor);
}
