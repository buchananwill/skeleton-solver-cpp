#pragma once

#include "layer_links.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "wavefront_member.h"

#include <span>
#include <vector>

// vertex-event.ts: a vertex event's arrivals read as runs round a ring, and the bearing of each gap's bisector.
namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver::detail
{
struct solver_state;

using merge_arrivals = strong_value<struct merge_arrivals_tag, std::vector<edge_id>>;

struct ring_arrivals
{
    wavefront_ring ring;
    merge_arrivals arrivals;
};

using merge_run = strong_value<struct merge_run_tag, std::vector<edge_id>>; // contiguous, in its ring's clockwise order

// contiguousRuns: the maximal runs of `members` in the cyclic order of `ring`; a ring of members alone is one run.
[[nodiscard]] std::vector<merge_run> find_contiguous_runs(wavefront_ring const& ring, std::span<edge_id const> members);
// mergeGaps: one gap for each run, from its last arrival to the next run's first departure; every run holds an edge.
[[nodiscard]] std::vector<merge_gap> make_merge_gaps(graph const& solved, std::span<merge_run const> runs);
// bearGaps: each gap's bisector sourced at `source` and linked, in the gaps' order; nothing retires here.
[[nodiscard]] std::vector<birth_token> bear_gaps(solver_state& state, layer_links& layer,
                                                 std::span<merge_gap const> gaps, node_id source);
// bisectionsForMerge, then the retirement of the arrivals once every gap is linked (events 59). Nothing is born where
// the arrivals are the whole ring.
[[nodiscard]] std::vector<birth_token> bear_merge(solver_state& state, layer_links& layer, ring_arrivals const& met,
                                                  node_id source);
}
