#pragma once

#include "coincident_events.h"
#include "cross_ring_runs.h"
#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "step_failure.h"
#include "third_fronts.h"
#include "wavefront_member.h"

#include <optional>
#include <span>
#include <vector>

// whole-events.ts: a layer's events resolved as whole vertex events on one ring.
namespace skeleton_solver::detail
{
struct collision_event;
struct layer_links;
struct solver_state;

struct merge_termination
{
    merge_arrivals arrivals; // the unaccepted edges of the merge, now terminated
    node_id node;
};

// WholeMerge; on one ring every placement is the ring and `meeting` is empty.
struct whole_merge
{
    coincident_merge merge;
    merge_placement placement;
    std::optional<third_front> meeting;
};

// The interiorPair and interiorNonAdjacent events, the only ones clustered into merges.
[[nodiscard]] bool is_merge_event(collision_event event);
// asWholeEvents: the layer's merges in canonical order, or none where a merge lies on no one ring or two merges share
// an edge. A layer's interior events alone are clustered; `unanchored_merge` is the clustering's failure.
[[nodiscard]] step_result<std::optional<std::vector<whole_merge>>>
find_whole_events(solver_state const& state, std::span<wavefront_ring const> rings,
                  std::span<collision_event const> events);
// resolveWholeMerge's bearing, the layer's only one of a whole merge: the ring placement bears what `bear_merge` bears
// for the termination's arrivals and node, and then the termination's arrivals retire once, whichever placement bore.
// The cross-ring placement, which node 8 alone builds, is refused as `several_rings` before anything changes. The
// caller has applied the `arrivals.size() < 2` guard and guarantees a step of a single ring.
[[nodiscard]] step_result<std::vector<birth_token>>
bear_whole_merge(solver_state& state, layer_links& layer, whole_merge const& whole, merge_termination const& at);
}
