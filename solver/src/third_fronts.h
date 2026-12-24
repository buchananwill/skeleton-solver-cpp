#pragma once

#include "coincident_events.h"
#include "collision_event.h"
#include "cross_ring_runs.h"
#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "wavefront_member.h"

#include <optional>
#include <span>
#include <vector>

// whole-events.ts ThirdFront and vertex-event.ts's third-front readings: which splits meet a merge, which of its gaps
// faces the struck wall, and the bearing of a merge whose node lies on that wall.
namespace skeleton_solver::detail
{
struct layer_links;
struct solver_state;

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

// Where the on-wall bearing cuts, and the node its bisectors are sourced at.
struct wall_meeting
{
    merge_position position;
    node_id source;
};

// meetsThirdFront: a split whose instigator is a member of the merge and neither end of whose struck segment is.
// Precondition: a split-typed event carries its struck segment, as every event the pricing makes does.
[[nodiscard]] bool meets_third_front(collision_event const& split, coincident_merge const& merge);
// wallFacingGap: the one gap that faces `wall`, or none where a gap has no direction, a gap grazes, or not exactly one
// faces; a NaN cosine is clear.
[[nodiscard]] std::optional<facing_gap> find_facing_gap(solver_state const& state, std::span<merge_gap const> gaps,
                                                        exterior_id wall);
// thirdFrontOf: none where no event meets the merge; otherwise its splits by edge ids, with a cut only where the
// meeting resolves. The runs are read over every member of the merge, accepted or not.
[[nodiscard]] std::optional<third_front> find_third_front(solver_state const& state, coincident_merge const& merge,
                                                          merge_placement const& placement,
                                                          std::span<collision_event const> events);
// bisectionsForMergeOnWall: the clear gaps' births in gap order, then the cut's towards the clockwise side and towards
// the widdershins side, each sourced at `at.source` and the cut made at `at.position`.
[[nodiscard]] std::vector<birth_token> bear_merge_on_wall(solver_state& state, layer_links& layer,
                                                          third_front_cut const& cut, wall_meeting at);
}
