#include "layer_links.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "third_fronts.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <map>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::facing_gap;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::third_front_cut;

void check_bear_merge_on_wall_bears_the_clear_gaps_then_cuts_at_the_merge();
// The six ring with bisectors 10 and 11 added to it: one ring, 4 to 11, in that order.
[[nodiscard]] solver_state make_linked_eight_ring_state();

void add_third_front_bear_rows()
{
    add_test("skeleton.solve_stages.third_fronts.bear.clear_gaps_first_then_the_cut_at_the_merges_position",
             check_bear_merge_on_wall_bears_the_clear_gaps_then_cuts_at_the_merge);
}

// Decision 19 on the eight ring, 4 to 11: the runs 5, 7 and 11 give the clear gap {5, 7, walls 1 and 2}, the facing gap
// {7, 11, walls 3 and 0} and the clear gap {11, 5, walls 2 and 3}. The clear gaps are borne first in gap order though
// the facing gap stands between them, then the cut of wall 1's segment from 8 to 9: towards the clockwise side from the
// piece's `from`, 8, to 7's clockwise neighbour, 8, and towards the widdershins side from 11's widdershins neighbour,
// 10, to the piece's end, 9. The cut lies at the merge's position, (1, 0.5), and not at node 2's, (2, 2).
void check_bear_merge_on_wall_bears_the_clear_gaps_then_cuts_at_the_merge()
{
    solver_state state = make_linked_eight_ring_state();
    layer_links layer;
    third_front_cut const cut{
        .gaps = {make_hand_merge_gap(gap_last_number{5}, gap_first_number{7}, clockwise_parent_number{1},
                                     widdershins_parent_number{2}),
                 make_hand_merge_gap(gap_last_number{7}, gap_first_number{11}, clockwise_parent_number{3},
                                     widdershins_parent_number{0}),
                 make_hand_merge_gap(gap_last_number{11}, gap_first_number{5}, clockwise_parent_number{2},
                                     widdershins_parent_number{3})},
        .facing = facing_gap{1},
        .segment = make_square_segment(exterior_id{1}, segment_from_id{edge_id{8}}, segment_to_id{edge_id{9}})};
    std::vector<birth_token> const born = skeleton_solver::detail::bear_merge_on_wall(
        state, layer, cut,
        skeleton_solver::detail::wall_meeting{.position = skeleton_solver::detail::merge_position{point(1.0, 0.5)},
                                              .source = node_id{2}});
    expect_births(layer, born,
                  {{.clockwise_parent = clockwise_parent_number{1},
                    .widdershins_parent = widdershins_parent_number{2},
                    .clockwise = clockwise_number{6},
                    .widdershins = widdershins_number{6},
                    .source = 2},
                   {.clockwise_parent = clockwise_parent_number{2},
                    .widdershins_parent = widdershins_parent_number{3},
                    .clockwise = clockwise_number{4},
                    .widdershins = widdershins_number{4},
                    .source = 2},
                   {.clockwise_parent = clockwise_parent_number{3},
                    .widdershins_parent = widdershins_parent_number{1},
                    .clockwise = clockwise_number{8},
                    .widdershins = widdershins_number{8},
                    .source = 2},
                   {.clockwise_parent = clockwise_parent_number{1},
                    .widdershins_parent = widdershins_parent_number{0},
                    .clockwise = clockwise_number{9},
                    .widdershins = widdershins_number{10},
                    .source = 2}});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{5, 0}, {7, 2}, {11, 1}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{5, 1}, {7, 0}, {11, 3}}));
    expect_division(layer, birth_token{2},
                    skeleton_solver::detail::division{
                        .wall = exterior_id{1}, .position = point(1.0, 0.5), .after = birth_token{3}});
}

solver_state make_linked_eight_ring_state()
{
    solver_state state = make_linked_six_ring_state();
    add_unlinked_bisector(state);
    add_unlinked_bisector(state);
    link_ring(state, {4, 5, 6, 7, 8, 9, 10, 11});
    return state;
}
}
