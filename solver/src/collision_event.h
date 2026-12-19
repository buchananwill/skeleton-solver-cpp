#pragma once

#include "arrival.h"
#include "ray_intersection.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/vector2.h"
#include "wavefront_member.h"

#include <array>
#include <map>
#include <optional>
#include <vector>

// types.ts CollisionEvent
namespace skeleton_solver::detail
{
enum class collision_type // in CollisionTypePriority's order
{
    interior_pair,
    interior_non_adjacent,
    interior_against_exterior,
    phantom_divergent_offset,
    out_of_bounds,
};

struct colliding_edges
{
    instigator_id instigator;
    collision_target_id target;
};

struct wavefront_segment
{
    exterior_id wall;
    segment_from_id from;
    segment_to_id to;
};

struct collision_event
{
    detail::arrival arrival;
    vector2 position;
    colliding_edges edges;
    intersection_kind intersection{}; // intersectionData[2]
    collision_type type{};
    std::optional<wavefront_segment> struck_segment; // a split's, kept when it is out of bounds
};

struct collision_memo
{
    std::map<std::array<int, 2>, std::vector<collision_event>> events; // [instigator, target]
};
}
