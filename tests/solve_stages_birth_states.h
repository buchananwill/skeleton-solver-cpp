#pragma once

#include "layer_births.h"
#include "layer_links.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <vector>

// The hand-written layers of the birth rows of skeleton.solve_stages, on the square's ring of four, bisectors 4 to 7.
namespace skeleton_solver_tests::detail
{
using birth_corner_number = skeleton_solver::strong_value<struct birth_corner_number_tag, int>;
using birth_source_number = skeleton_solver::strong_value<struct birth_source_number_tag, int>;
using beside_member_number = skeleton_solver::strong_value<struct beside_member_number_tag, int>;
using ahead_member_number = skeleton_solver::strong_value<struct ahead_member_number_tag, int>;
using token_lists = std::vector<std::vector<int>>; // each event's births, as the numbers of their tokens
using outgoing_numbers = skeleton_solver::strong_value<struct outgoing_numbers_tag, std::vector<int>>;
using partition_numbers = skeleton_solver::strong_value<struct partition_numbers_tag, std::vector<int>>;

using id_lists = std::vector<std::vector<int>>;

// The births a layer is expected to give: the bisectors, as numbers, that go on and the partition births among them.
struct expected_births
{
    outgoing_numbers outgoing;
    partition_numbers partitions;
};

// A corner birth, sourced at `source`.
struct ringed_birth
{
    birth_corner_number corner;
    birth_source_number source;
};

// A corner birth in a ring of two with the bisector `member`.
struct beside_birth
{
    birth_corner_number corner;
    beside_member_number member;
};

// A birth as the square's first bisector at `corner` is born: its own wall clockwise and the wall before it
// widdershins, sourced at `source`.
[[nodiscard]] hand_birth make_square_corner_birth(birth_corner_number corner, birth_source_number source,
                                                  clockwise_number clockwise, widdershins_number widdershins);
// The same, sourced at its own corner.
[[nodiscard]] hand_birth make_square_corner_birth(birth_corner_number corner, clockwise_number clockwise,
                                                  widdershins_number widdershins);
// Two corner births with each other's token as both their links.
[[nodiscard]] skeleton_solver::detail::layer_links make_ringed_pair(ringed_birth first, ringed_birth second);
// Corner births each in a ring of two with its bisector, which takes the birth of its own index as both its neighbours.
[[nodiscard]] skeleton_solver::detail::layer_links
make_layer_beside_bisectors(skeleton_solver::detail::solver_state& state, std::vector<beside_birth> const& births);
// The births 0 and 1 stand in that order between 4 and `ahead`'s widdershins neighbour, 1 sourced at `source`: both are
// corner 0's, so 1 repeats 0 where it shares its node.
[[nodiscard]] skeleton_solver::detail::layer_links
make_repeat_layer(skeleton_solver::detail::solver_state& state, ahead_member_number ahead, birth_source_number source);

[[nodiscard]] std::vector<std::vector<skeleton_solver::detail::birth_token>> make_borne(token_lists const& borne);
// Bears the births of the events over the ring's members, 4 to 7.
[[nodiscard]] skeleton_solver::detail::step_result<skeleton_solver::detail::layer_births>
bear_ring_births(skeleton_solver::detail::solver_state& state, skeleton_solver::detail::layer_links& layer,
                 token_lists const& borne);
// The same, expecting the births to be borne as the numbers say.
void expect_ring_births(skeleton_solver::detail::solver_state& state, skeleton_solver::detail::layer_links& layer,
                        token_lists const& borne, expected_births const& expected);
// Two births at one node, ringed on each other, are the residue of a closed face: nothing is born and the layer ends
// empty, whatever way the events bore them.
void expect_ring_at_one_node_never_born(token_lists const& borne);
// Each child step's members, as numbers.
[[nodiscard]] id_lists list_children(std::vector<skeleton_solver::detail::step_input> const& children);
// The clockwise parent of the bisector `id`, as a number.
[[nodiscard]] int read_clockwise_parent(skeleton_solver::detail::solver_state const& state,
                                        skeleton_solver::edge_id id);
}
