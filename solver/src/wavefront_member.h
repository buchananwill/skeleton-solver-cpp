#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"

#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// wavefront-links.ts: upstream's numbers in the link arrays: an id, a token below -1, or -1 as no value.
using birth_token = strong_value<struct birth_token_tag, int>; // a layer's n-th pending birth, from 0
using wavefront_member = std::variant<edge_id, birth_token>;
using clockwise_link = strong_value<struct clockwise_link_tag, std::optional<wavefront_member>>;
using widdershins_link = strong_value<struct widdershins_link_tag, std::optional<wavefront_member>>;
using instigator_id = strong_value<struct instigator_id_tag, edge_id>;
using collision_target_id = strong_value<struct collision_target_id_tag, edge_id>; // a bisector or a struck wall
using segment_from_id = strong_value<struct segment_from_id_tag, edge_id>;
using segment_to_id = strong_value<struct segment_to_id_tag, edge_id>;
using last_arrival_id = strong_value<struct last_arrival_id_tag, edge_id>;
using first_departure_id = strong_value<struct first_departure_id_tag, edge_id>;
using widdershins_collider_id = strong_value<struct widdershins_collider_id_tag, edge_id>;
using clockwise_collider_id = strong_value<struct clockwise_collider_id_tag, edge_id>;
using wavefront_ring = strong_value<struct wavefront_ring_tag, std::vector<edge_id>>; // clockwise

struct wavefront_links
{
    clockwise_link clockwise;
    widdershins_link widdershins;
};

struct linked_segment // a segment before it is known to be sound
{
    segment_from_id from;
    clockwise_link to;
};

struct collapse_sides
{
    widdershins_collider_id widdershins;
    clockwise_collider_id clockwise;
};
}
