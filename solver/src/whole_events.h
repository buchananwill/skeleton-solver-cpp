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

// whole-events.ts: a layer's events resolved as whole vertex events, each on one ring or as one run on each of two.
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

// WholeMerge; `meeting` is set only on a step of several rings.
struct whole_merge
{
    coincident_merge merge;
    merge_placement placement;
    std::optional<third_front> meeting;
};

// The interiorPair and interiorNonAdjacent events, the only ones clustered into merges.
[[nodiscard]] bool is_merge_event(collision_event event);
// asWholeEvents: the merges clustered from a layer's interior events in canonical order, each on the first ring that
// holds it or else across two rings, none where one has no placement or two share an edge, and `unanchored_merge` where
// the clustering fails.
[[nodiscard]] step_result<std::optional<std::vector<whole_merge>>>
find_whole_events(solver_state const& state, std::span<wavefront_ring const> rings,
                  std::span<collision_event const> events);
// withThirdFronts: each merge takes the third front its runs, walls and weights give, read before any event resolves,
// and the caller attaches them only on a step of several rings.
void attach_third_fronts(solver_state const& state, std::span<whole_merge> merges,
                         std::span<collision_event const> events);
// bisectionsOfWholeMerge and resolveWholeMerge's one retire, after the caller's `arrivals.size() < 2` guard: the
// on-wall cut where the third front has one, else the gaps of the two runs where the merge lies across rings, else what
// `bear_merge` bears for the termination's arrivals, and then those arrivals retire once, whichever bore.
[[nodiscard]] std::vector<birth_token> bear_whole_merge(solver_state& state, layer_links& layer,
                                                        whole_merge const& whole, merge_termination const& at);
}
