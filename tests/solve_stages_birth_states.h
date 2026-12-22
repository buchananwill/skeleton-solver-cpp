#pragma once

#include "layer_births.h"
#include "layer_links.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <optional>
#include <vector>

// The hand-written layers of the birth rows of skeleton.solve_stages, on the square's ring of four, bisectors 4 to 7.
namespace skeleton_solver_tests::detail
{
using birth_corner_number = skeleton_solver::strong_value<struct birth_corner_number_tag, int>;
using birth_source_number = skeleton_solver::strong_value<struct birth_source_number_tag, int>;
using beside_member_number = skeleton_solver::strong_value<struct beside_member_number_tag, int>;
using token_lists = std::vector<std::vector<int>>;

// A birth as the square's first bisector at `corner` is born: its own wall clockwise and the wall before it
// widdershins, sourced at `source`.
[[nodiscard]] hand_birth make_square_corner_birth(birth_corner_number corner, birth_source_number source,
                                                  clockwise_number clockwise, widdershins_number widdershins);
// The same, sourced at its own corner.
[[nodiscard]] hand_birth make_square_corner_birth(birth_corner_number corner, clockwise_number clockwise,
                                                  widdershins_number widdershins);
// A corner birth in a ring of two with the bisector `member`, which `link_ring_of_two` links.
[[nodiscard]] hand_birth make_birth_beside_bisector(birth_corner_number corner, beside_member_number member);
// The bisector `member` has the n-th pending birth as both its neighbours.
void link_ring_of_two(skeleton_solver::detail::solver_state& state, beside_member_number member, int token);

// Bears the births, the events' tokens given as numbers; a failure fails the row and gives nothing.
[[nodiscard]] std::optional<skeleton_solver::detail::layer_births>
bear_listed_births(skeleton_solver::detail::solver_state& state, skeleton_solver::detail::layer_links& layer,
                   std::vector<int> const& members, token_lists const& borne);
void expect_births(std::optional<skeleton_solver::detail::layer_births> const& births, std::vector<int> const& outgoing,
                   std::vector<int> const& partitions);
// The clockwise parent of the bisector `id`, as a number.
[[nodiscard]] int read_clockwise_parent(skeleton_solver::detail::solver_state const& state,
                                        skeleton_solver::edge_id id);
}
