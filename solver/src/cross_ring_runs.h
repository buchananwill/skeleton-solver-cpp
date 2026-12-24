#pragma once

#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "wavefront_member.h"

#include <array>
#include <optional>
#include <span>
#include <variant>

// vertex-event.ts CrossRingRuns and crossRingRuns, and whole-events.ts MergePlacement.
namespace skeleton_solver::detail
{
using cross_ring_runs = std::array<merge_run, 2>; // one run on each of two rings, each in its ring's clockwise order
using merge_placement = std::variant<wavefront_ring, cross_ring_runs>;

// crossRingRuns: absent unless the rings the merge touches are exactly two, holding every member once between them,
// and each holds one contiguous run that is not its whole ring; the run on the ring first in `rings` comes first.
[[nodiscard]] std::optional<cross_ring_runs> find_cross_ring_runs(std::span<wavefront_ring const> rings,
                                                                  std::span<edge_id const> merge_edges);
}
