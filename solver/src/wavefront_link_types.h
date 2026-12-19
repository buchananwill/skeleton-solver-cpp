#pragma once

#include "wavefront_member.h"

// wavefront-links.ts: the structs that carry the link numbers; its functions are wavefront_links.h's.
namespace skeleton_solver::detail
{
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
