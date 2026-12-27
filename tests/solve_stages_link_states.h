#pragma once

#include "solver_state.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <optional>
#include <string>
#include <vector>

// The hand-written wavefront states of the link rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using clockwise_number = skeleton_solver::strong_value<struct clockwise_number_tag, int>;
using widdershins_number = skeleton_solver::strong_value<struct widdershins_number_tag, int>;

// A link as upstream numbers it: an id, -1 for none, and -2 - n for the n-th pending birth.
[[nodiscard]] int to_token_number(int index); // the birth's number from its index, and its index from its number
[[nodiscard]] skeleton_solver::detail::wavefront_member make_member(int number); // not -1
[[nodiscard]] std::optional<skeleton_solver::detail::wavefront_member> make_link(int number);
[[nodiscard]] int number_link(std::optional<skeleton_solver::detail::wavefront_member> link);
[[nodiscard]] skeleton_solver::detail::wavefront_links make_wavefront_links(clockwise_number clockwise,
                                                                            widdershins_number widdershins);
void expect_link_numbers(skeleton_solver::detail::wavefront_links const& links, clockwise_number clockwise,
                         widdershins_number widdershins, std::string const& holder);
void set_links(skeleton_solver::detail::solver_state& state, skeleton_solver::edge_id id, clockwise_number clockwise,
               widdershins_number widdershins);
void expect_links(skeleton_solver::detail::solver_state const& state, skeleton_solver::edge_id id,
                  clockwise_number clockwise, widdershins_number widdershins);
// Sets only a clockwise link, to an edge id that need not be a stored bisector's.
void set_clockwise_edge(skeleton_solver::detail::solver_state& state, skeleton_solver::edge_id id,
                        skeleton_solver::edge_id target);
void expect_same_graph_and_acceptance(skeleton_solver::detail::solver_state const& actual,
                                      skeleton_solver::detail::solver_state const& expected);
// The graph, the acceptance, every link and the diagnostics are as `before`; the memo alone may differ.
void expect_state_unchanged(skeleton_solver::detail::solver_state const& state,
                            skeleton_solver::detail::solver_state const& before);
// Links `ring` as one ring: each member's clockwise neighbour is the next, its widdershins one the one before.
void link_ring(skeleton_solver::detail::solver_state& state, std::vector<int> const& ring);

// One bisector at each exterior node e, with clockwise parent wall e and widdershins parent previous_wall[e], and no
// link written.
void add_first_bisectors(skeleton_solver::detail::solver_state& state, std::vector<int> const& previous_wall);
// The wall before each of the square's walls, by wall number.
[[nodiscard]] std::vector<int> make_square_previous_walls();
// The square's bisectors 4 to 7, unlinked.
[[nodiscard]] skeleton_solver::detail::solver_state make_unlinked_square_state();
// The square's bisectors 4 to 7, linked as one ring of four: 4's clockwise neighbour is 5 and its widdershins one is 7.
[[nodiscard]] skeleton_solver::detail::solver_state make_linked_square_state();
// The holed boundary's bisectors 8 to 11 and 12 to 15, unlinked.
[[nodiscard]] skeleton_solver::detail::solver_state make_unlinked_holed_state();
// The holed boundary's bisectors 8 to 11 and 12 to 15, linked as one ring of four in each loop.
[[nodiscard]] skeleton_solver::detail::solver_state make_linked_holed_state();
}
