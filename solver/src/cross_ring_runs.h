#pragma once

#include "vertex_event.h"
#include "wavefront_member.h"

#include <array>
#include <variant>

// vertex-event.ts CrossRingRuns and whole-events.ts MergePlacement, types alone.
namespace skeleton_solver::detail
{
using cross_ring_runs = std::array<merge_run, 2>; // one run on each of two rings, each in its ring's clockwise order
using merge_placement = std::variant<wavefront_ring, cross_ring_runs>;
}
