#pragma once

#include "arrival.h"
#include "geometry_roles.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"

#include <optional>

namespace skeleton_solver::detail
{
struct solver_state;

// SplitOffsetResult, less its budgets: the arrival, the event point and the instigator against the wall's ray.
struct split_offset
{
    arrival at;
    vector2 position;
    intersection_kind kind{};
};

// The rate towards the struck wall as the incenter form spells it, -cross(d, e), and as the direct strike spells it,
// cross(-d, e): they differ in the sign of an exact zero.
[[nodiscard]] double compute_incenter_rate(bisector_basis instigator, wall_basis wall);
[[nodiscard]] double compute_strike_rate(bisector_basis instigator, wall_basis wall);
[[nodiscard]] std::optional<split_offset> find_offset_via_incenter(solver_state const& state, edge_id instigator,
                                                                   exterior_id wall);
[[nodiscard]] std::optional<split_offset> find_offset_by_direct_strike(solver_state const& state, edge_id instigator,
                                                                       exterior_id wall, ray_intersection forward);
}
