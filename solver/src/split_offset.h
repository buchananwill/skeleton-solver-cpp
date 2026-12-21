#pragma once

#include "arrival.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"
#include "wavefront_member.h"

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

// findOffsetViaIncenter.
[[nodiscard]] std::optional<split_offset> find_offset_via_incenter(solver_state const& state, instigator_id instigator,
                                                                   exterior_id wall);
// findOffsetByDirectStrike, on `forward`, where the instigator's ray meets the wall's.
[[nodiscard]] std::optional<split_offset> find_offset_by_direct_strike(solver_state const& state,
                                                                       instigator_id instigator, exterior_id wall,
                                                                       ray_intersection forward);
}
