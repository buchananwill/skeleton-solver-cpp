#pragma once

#include "solver_state.h"
#include "wavefront_member.h"

#include <optional>
#include <vector>

// The hand-written wavefront states of the link rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// A link as upstream numbers it: an id, -1 for none, and -2 - n for the n-th pending birth.
[[nodiscard]] skeleton_solver::detail::wavefront_member make_member(int number); // not -1
[[nodiscard]] std::optional<skeleton_solver::detail::wavefront_member> make_link(int number);
[[nodiscard]] int number_link(std::optional<skeleton_solver::detail::wavefront_member> const& link);
void set_links(skeleton_solver::detail::solver_state& state, int id, int clockwise, int widdershins);

// One bisector at each exterior node e, with clockwise parent wall e and widdershins parent previous_wall[e], and no
// link written.
void add_first_bisectors(skeleton_solver::detail::solver_state& state, std::vector<int> const& previous_wall);
// The square's bisectors 4 to 7, linked as one ring of four: 4's clockwise neighbour is 5 and its widdershins one is 7.
[[nodiscard]] skeleton_solver::detail::solver_state make_linked_square_state();
// The holed boundary's bisectors 8 to 11 and 12 to 15, linked as one ring of four in each loop.
[[nodiscard]] skeleton_solver::detail::solver_state make_linked_holed_state();
}
