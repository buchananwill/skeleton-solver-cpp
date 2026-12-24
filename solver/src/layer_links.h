#pragma once

#include "bisection.h"
#include "collision_event.h"
#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "step_failure.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <array>
#include <map>
#include <span>
#include <vector>

// layer-links.ts: one layer's link state, and the writes that link and settle it.
namespace skeleton_solver::detail
{
struct solver_state;

struct pending_birth
{
    bisection born;
    wavefront_links links;
    bool is_pending{true};
};

// A cut a split made in one segment of `wall`: the birth `after` opens the piece ahead of it.
struct division
{
    exterior_id wall;
    vector2 position;
    birth_token after;
};

using clockwise_successors = strong_value<struct clockwise_successors_tag, std::map<int, birth_token>>;
using widdershins_successors = strong_value<struct widdershins_successors_tag, std::map<int, birth_token>>;

// LayerLinks; holds no state by reference, so every function takes the state it reads and writes.
struct layer_links
{
    std::vector<pending_birth> births;                 // by token, which is creation order
    detail::clockwise_successors clockwise_successors; // by retired bisector
    detail::widdershins_successors widdershins_successors;
    std::map<int, division> divisions; // by the token before the cut
};

struct split_strike
{
    instigator_id instigator;
    wavefront_segment segment;
    vector2 position;
};

// An on-wall cut: the merge's gap that faces the struck wall, and where that wall's segment is cut.
struct wall_cut
{
    merge_gap gap;
    wavefront_segment segment;
    vector2 position;
};

// linkPairCollapse: fails as `non_adjacent_collapse`, before it changes anything, where the clockwise collider is not
// the widdershins collider's clockwise neighbour.
[[nodiscard]] step_result<birth_token> link_pair_collapse(solver_state& state, layer_links& layer, collapse_sides sides,
                                                          bisection born);
// linkVertexToVertex: `born` is the instigator's clockwise parent with the target's widdershins parent, then the
// target's clockwise parent with the instigator's widdershins one.
[[nodiscard]] std::array<birth_token, 2> link_vertex_to_vertex(solver_state& state, layer_links& layer,
                                                               colliding_edges pair, std::array<bisection, 2> born);
// linkSplit: `born` is the bisection towards the clockwise side, then the one towards the widdershins side.
[[nodiscard]] std::array<birth_token, 2> link_split(solver_state& state, layer_links& layer, split_strike strike,
                                                    std::array<bisection, 2> born);
// linkMergeGap
[[nodiscard]] birth_token link_merge_gap(solver_state& state, layer_links& layer, merge_gap gap, bisection born);
// linkMergeGapOnWall: `born` is the bisection towards the clockwise side, then the one towards the widdershins side;
// the gap's arrivals are not retired, and each records its successor.
[[nodiscard]] std::array<birth_token, 2> link_merge_gap_on_wall(solver_state& state, layer_links& layer, wall_cut cut,
                                                                std::array<bisection, 2> born);
// linkBirth: the token is replaced by `born` wherever it stands; a token that is not pending changes nothing. A `born`
// without a stored slot keeps no links, as an id past the slots reads as none.
void link_birth(solver_state& state, layer_links& layer, birth_token token, edge_id born);
// partitionArc
[[nodiscard]] int measure_partition_arc(solver_state const& state, layer_links const& layer, birth_token token);
// birthsClosedAtOneNode
[[nodiscard]] std::vector<birth_token> find_births_closed_at_one_node(solver_state const& state,
                                                                      layer_links const& layer);
// droppableBirths
[[nodiscard]] std::vector<birth_token> find_droppable_births(solver_state const& state, layer_links const& layer,
                                                             std::span<birth_token const> candidates);
// settleLayerLinks
void settle_layer(solver_state& state, layer_links& layer);
}
