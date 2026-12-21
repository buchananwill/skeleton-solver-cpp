#pragma once

#include "collision_event.h"
#include "ray_intersection.h"
#include "solve_stages_split_checks.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

namespace skeleton_solver::detail
{
enum class ring_direction;
struct arrival;
struct solver_state;
}

// The split calls and expectations on the strip states.
namespace skeleton_solver_tests::detail
{
// The strip's one segment.
[[nodiscard]] skeleton_solver::detail::wavefront_segment make_strip_segment();
// A split of the strip's one segment.
[[nodiscard]] expected_split make_strip_split(skeleton_solver::edge_id instigator, skeleton_solver::detail::arrival at,
                                              skeleton_solver::vector2 position,
                                              skeleton_solver::detail::intersection_kind kind);
[[nodiscard]] split_result split_via_bisector(skeleton_solver::detail::solver_state const& state,
                                              skeleton_solver::edge_id instigator,
                                              skeleton_solver::detail::ring_direction direction);
[[nodiscard]] split_result split_from_wall(skeleton_solver::detail::solver_state const& state,
                                           skeleton_solver::edge_id instigator);
}
