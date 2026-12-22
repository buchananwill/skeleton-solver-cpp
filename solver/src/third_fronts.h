#pragma once

#include "collision_event.h"
#include "layer_links.h"
#include "skeleton_solver/strong_value.h"

#include <optional>
#include <vector>

// whole-events.ts ThirdFront and the resolution it holds, types alone.
namespace skeleton_solver::detail
{
using facing_gap = strong_value<struct facing_gap_tag, int>; // an index into the gaps

struct third_front_cut
{
    std::vector<merge_gap> gaps;
    facing_gap facing;
    wavefront_segment segment;
};

struct third_front
{
    std::vector<collision_event> splits;
    std::optional<third_front_cut> cut; // absent where the meeting stays refused
};
}
