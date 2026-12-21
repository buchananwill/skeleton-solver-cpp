#pragma once

#include "bisection.h"
#include "layer_links.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <map>
#include <vector>

// The hand-written layers and wavefronts of the layer link rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using clockwise_parent_number = skeleton_solver::strong_value<struct clockwise_parent_number_tag, int>;
using widdershins_parent_number = skeleton_solver::strong_value<struct widdershins_parent_number_tag, int>;
using birth_index = skeleton_solver::strong_value<struct birth_index_tag, int>;
using strike_instigator_number = skeleton_solver::strong_value<struct strike_instigator_number_tag, int>;
using strike_from_number = skeleton_solver::strong_value<struct strike_from_number_tag, int>;
using strike_to_number = skeleton_solver::strong_value<struct strike_to_number_tag, int>;

// A pending birth as the rows write it: its parents, its links as upstream numbers them, and its source node.
struct hand_birth
{
    clockwise_parent_number clockwise_parent;
    widdershins_parent_number widdershins_parent;
    clockwise_number clockwise;
    widdershins_number widdershins;
    int source{0};
};

// The number upstream gives the n-th pending birth.
[[nodiscard]] int token_number(int index);
[[nodiscard]] skeleton_solver::detail::bisection make_hand_bisection(clockwise_parent_number clockwise_parent,
                                                                     widdershins_parent_number widdershins_parent);
[[nodiscard]] skeleton_solver::detail::layer_links make_layer(std::vector<hand_birth> const& births);
void expect_birth_links(skeleton_solver::detail::layer_links const& layer, birth_index birth,
                        clockwise_number clockwise, widdershins_number widdershins);
void expect_birth_parents(skeleton_solver::detail::layer_links const& layer, birth_index birth,
                          clockwise_parent_number clockwise_parent, widdershins_parent_number widdershins_parent);
// The token each retired bisector was given as its successor, as numbers.
[[nodiscard]] std::map<int, int> list_successors(std::map<int, skeleton_solver::detail::birth_token> const& successors);
// A cut of a segment of `wall` at `position`, the birth `after` opening the piece ahead of it.
struct hand_division
{
    skeleton_solver::exterior_id wall;
    skeleton_solver::vector2 position;
    birth_index after;
};
void add_hand_division(skeleton_solver::detail::layer_links& layer, birth_index before, hand_division cut);
void expect_division(skeleton_solver::detail::layer_links const& layer, birth_index before, hand_division expected);

// A split by `instigator` of the segment of wall 3 from `from` to `to`, struck at `position`.
[[nodiscard]] skeleton_solver::detail::split_strike make_wall_three_strike(strike_instigator_number instigator,
                                                                           strike_from_number from, strike_to_number to,
                                                                           skeleton_solver::vector2 position);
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
[[nodiscard]] skeleton_solver::detail::layer_links make_cut_layer();
void expect_square_ring_unchanged(skeleton_solver::detail::solver_state const& state);
}
