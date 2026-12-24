#pragma once

#include "bisection.h"
#include "collision_event.h"
#include "layer_links.h"
#include "merge_types.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <map>
#include <vector>

// The hand-written layers and wavefronts of the layer link rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using clockwise_parent_number = skeleton_solver::strong_value<struct clockwise_parent_number_tag, int>;
using widdershins_parent_number = skeleton_solver::strong_value<struct widdershins_parent_number_tag, int>;
using strike_instigator_number = skeleton_solver::strong_value<struct strike_instigator_number_tag, int>;
using strike_from_number = skeleton_solver::strong_value<struct strike_from_number_tag, int>;
using strike_to_number = skeleton_solver::strong_value<struct strike_to_number_tag, int>;
using gap_last_number = skeleton_solver::strong_value<struct gap_last_number_tag, int>;
using gap_first_number = skeleton_solver::strong_value<struct gap_first_number_tag, int>;

// A pending birth as the rows write it: its parents, its links as upstream numbers them, and its source node.
struct hand_birth
{
    clockwise_parent_number clockwise_parent;
    widdershins_parent_number widdershins_parent;
    clockwise_number clockwise;
    widdershins_number widdershins;
    int source{0};
};

[[nodiscard]] skeleton_solver::detail::bisection make_hand_bisection(clockwise_parent_number clockwise_parent,
                                                                     widdershins_parent_number widdershins_parent,
                                                                     skeleton_solver::node_id source);
// The same, sourced at node 0.
[[nodiscard]] skeleton_solver::detail::bisection make_hand_bisection(clockwise_parent_number clockwise_parent,
                                                                     widdershins_parent_number widdershins_parent);
// 55's worked gap's bisection: clockwise parent 1 and widdershins parent 3.
[[nodiscard]] skeleton_solver::detail::bisection make_worked_bisection();
[[nodiscard]] skeleton_solver::detail::layer_links make_layer(std::vector<hand_birth> const& births);
void expect_birth_links(skeleton_solver::detail::layer_links const& layer, skeleton_solver::detail::birth_token birth,
                        clockwise_number clockwise, widdershins_number widdershins);
void expect_birth_parents(skeleton_solver::detail::layer_links const& layer, skeleton_solver::detail::birth_token birth,
                          clockwise_parent_number clockwise_parent, widdershins_parent_number widdershins_parent);
// The tokens a step gave as `born` are 0 to n - 1 in order, and the layer's births are `expected`, sources included.
void expect_births(skeleton_solver::detail::layer_links const& layer,
                   std::vector<skeleton_solver::detail::birth_token> const& born,
                   std::vector<hand_birth> const& expected);
// The token each retired bisector was given as its successor, as numbers.
[[nodiscard]] std::map<int, int> list_successors(std::map<int, skeleton_solver::detail::birth_token> const& successors);
void expect_layer_empty(skeleton_solver::detail::layer_links const& layer);
void add_hand_division(skeleton_solver::detail::layer_links& layer, skeleton_solver::detail::birth_token before,
                       skeleton_solver::detail::division cut);
void expect_division(skeleton_solver::detail::layer_links const& layer, skeleton_solver::detail::birth_token before,
                     skeleton_solver::detail::division expected);
// A cut of a segment of wall 3 at the cut position, closing the piece before the birth `before`; the next birth opens
// the piece ahead of it.
void add_wall_three_cut(skeleton_solver::detail::layer_links& layer, skeleton_solver::detail::birth_token before);

// Adds one bisector with no links, whose id is returned.
skeleton_solver::edge_id add_unlinked_bisector(skeleton_solver::detail::solver_state& state);
// A merge's gap from `first` round to `last`, linked as the worked gap is: the bisection has parents 1 and 3, which
// the gap's own walls, 2 and 0, are not.
skeleton_solver::detail::birth_token link_worked_gap_between(skeleton_solver::detail::solver_state& state,
                                                             skeleton_solver::detail::layer_links& layer,
                                                             gap_last_number last, gap_first_number first);
// 55's worked gap: 4 and 5 of the square as one run, whose last arrival is 5 and first departure is 4.
skeleton_solver::detail::birth_token link_worked_gap(skeleton_solver::detail::solver_state& state,
                                                     skeleton_solver::detail::layer_links& layer);

// The segment of wall 3 from `from` to `to`.
[[nodiscard]] skeleton_solver::detail::wavefront_segment make_wall_three_segment(strike_from_number from,
                                                                                 strike_to_number to);
// A split by `instigator` of the segment of wall 3 from `from` to `to`, struck at `position`.
[[nodiscard]] skeleton_solver::detail::split_strike make_wall_three_strike(strike_instigator_number instigator,
                                                                           strike_from_number from, strike_to_number to,
                                                                           skeleton_solver::vector2 position);
// Splits as the strike says, the first birth towards the clockwise side with the instigator's clockwise parent and the
// wall as its widdershins parent, the second towards the widdershins side; the layer numbers them after its own births.
void split_and_expect_tokens(skeleton_solver::detail::solver_state& state, skeleton_solver::detail::layer_links& layer,
                             skeleton_solver::detail::split_strike strike);
// The struck positions of the walk's rows, along wall 3 whose basis is (-1, 0): the cut is at x = 1, and a position
// behind it along the wall has the greater x.
[[nodiscard]] skeleton_solver::vector2 make_cut_position();
[[nodiscard]] skeleton_solver::vector2 make_position_behind_cut();
[[nodiscard]] skeleton_solver::vector2 make_position_past_cut();

// The square's ring of four, and bisectors 8 and 9 added to it: one ring, 4 to 9, in that order.
[[nodiscard]] skeleton_solver::detail::solver_state make_linked_six_ring_state();
// Adds bisectors 10 and 11, a ring of their own.
void add_lone_ring(skeleton_solver::detail::solver_state& state);
// The six ring after bisector 5 struck the segment of wall 3 from 8 to 9 at the cut position: 5 retired, the births 0
// and 1 standing as the layer has them.
[[nodiscard]] skeleton_solver::detail::solver_state make_cut_six_ring_state();
// The births 0 and 1 of that split, the first's clockwise link and the second's widdershins link as given, with the cut
// between them and 5's successors recorded.
[[nodiscard]] skeleton_solver::detail::layer_links make_cut_layer(clockwise_number first_clockwise,
                                                                  widdershins_number second_widdershins);
void expect_square_ring_unchanged(skeleton_solver::detail::solver_state const& state);

// A merge's gap from `first` round to `last`, facing the walls given.
[[nodiscard]] skeleton_solver::detail::merge_gap make_hand_merge_gap(gap_last_number last, gap_first_number first,
                                                                     clockwise_parent_number clockwise_wall,
                                                                     widdershins_parent_number widdershins_wall);
// The two births of a cut of wall 3: the first with clockwise parent 1 and the wall as its widdershins parent, the
// second with the wall as its clockwise parent and widdershins parent 0.
[[nodiscard]] std::array<skeleton_solver::detail::bisection, 2> make_wall_three_cut_bisections();
// A cut's two tokens are the layer's next two, `first` and the one after it.
void expect_cut_tokens(std::array<skeleton_solver::detail::birth_token, 2> tokens, std::size_t first);
}
