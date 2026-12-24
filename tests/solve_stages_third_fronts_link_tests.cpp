#include "bisection.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "layer_links.h"
#include "merge_types.h"
#include "pun_check.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::wall_cut, gap, segment, position);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::link_merge_gap_on_wall));

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;

// A merge's facing gap as the rows write it, from its last arrival round to its first departure, and the segment of
// wall 3 its cut strikes at `position`.
struct hand_wall_cut
{
    gap_last_number last;
    gap_first_number first;
    strike_from_number from;
    strike_to_number to;
    skeleton_solver::vector2 position;
};

// A striker's ring that only one of the gap's arrivals stands on, and the links of the births, whose other sides follow
// the second piece of the cut segment.
struct union_row
{
    std::string name;
    gap_last_number last;
    gap_first_number first;
    clockwise_number before_clockwise;
    widdershins_number after_widdershins;
};

void check_on_wall_cut_joins_a_ring_of_four();
void check_on_wall_cut_on_a_ring_of_two();
void check_on_wall_piece_is_on_the_union_of_rings(union_row const& row);
void check_on_wall_cut_records_both_successors();
void check_on_wall_cut_is_recorded_as_a_splits_is();
void cut_on_wall_and_expect_tokens(solver_state& state, layer_links& layer, hand_wall_cut cut);
void cut_hole_run_on_outer_wall(solver_state& state, layer_links& layer);

void add_third_front_link_rows()
{
    add_test("skeleton.solve_stages.third_fronts.link.ring_of_four", check_on_wall_cut_joins_a_ring_of_four);
    add_test("skeleton.solve_stages.third_fronts.link.ring_of_two", check_on_wall_cut_on_a_ring_of_two);
    std::vector<union_row> const rows{{.name = "ring_through_the_first_departure",
                                       .last = gap_last_number{10},
                                       .first = gap_first_number{4},
                                       .before_clockwise = clockwise_number{11},
                                       .after_widdershins = widdershins_number{9}},
                                      {.name = "ring_through_the_last_arrival",
                                       .last = gap_last_number{4},
                                       .first = gap_first_number{10},
                                       .before_clockwise = clockwise_number{to_token_number(1)},
                                       .after_widdershins = widdershins_number{11}}};
    for (union_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.link.union_of_rings." + row.name,
                 [row] { check_on_wall_piece_is_on_the_union_of_rings(row); });
    }
    add_test("skeleton.solve_stages.third_fronts.link.both_successors_recorded",
             check_on_wall_cut_records_both_successors);
    add_test("skeleton.solve_stages.third_fronts.link.cut_recorded_as_a_splits_is",
             check_on_wall_cut_is_recorded_as_a_splits_is);
}

// The first birth has the facing gap's clockwise wall 1 with the struck wall 3, the second the struck wall with the
// gap's widdershins wall 0; the layer numbers them after its own births.
void cut_on_wall_and_expect_tokens(solver_state& state, layer_links& layer, hand_wall_cut cut)
{
    std::size_t const first = layer.births.size();
    std::array<birth_token, 2> const tokens = skeleton_solver::detail::link_merge_gap_on_wall(
        state, layer,
        skeleton_solver::detail::wall_cut{
            .gap =
                skeleton_solver::detail::merge_gap{
                    .last_arrival = skeleton_solver::detail::last_arrival_id{edge_id{cut.last.value}},
                    .first_departure = skeleton_solver::detail::first_departure_id{edge_id{cut.first.value}},
                    .clockwise_wall = skeleton_solver::clockwise_parent_id{edge_id{1}},
                    .widdershins_wall = skeleton_solver::widdershins_parent_id{edge_id{0}}},
            .segment = make_wall_three_segment(cut.from, cut.to),
            .position = cut.position},
        {make_hand_bisection(clockwise_parent_number{1}, widdershins_parent_number{3}),
         make_hand_bisection(clockwise_parent_number{3}, widdershins_parent_number{0})});
    EXPECT_EQ(static_cast<std::size_t>(tokens[0].value), first);
    EXPECT_EQ(static_cast<std::size_t>(tokens[1].value), first + 1);
}

// On the holed state, the hole's run 13 and 14 meets the outer ring's segment of wall 3 from 11 to 8: its facing gap is
// from 14 round to 13.
void cut_hole_run_on_outer_wall(solver_state& state, layer_links& layer)
{
    cut_on_wall_and_expect_tokens(state, layer,
                                  hand_wall_cut{.last = gap_last_number{14},
                                                .first = gap_first_number{13},
                                                .from = strike_from_number{11},
                                                .to = strike_to_number{8},
                                                .position = make_cut_position()});
}

// 19: the first birth stands from the piece's start 11 to the last arrival's clockwise neighbour 15, the second from
// the first departure's widdershins neighbour 12 to the piece's end 8, joining the two rings of four into one. The
// arrivals are not retired: the merge retires them after bearing.
void check_on_wall_cut_joins_a_ring_of_four()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    cut_hole_run_on_outer_wall(state, layer);
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_parents(layer, birth_token{1}, clockwise_parent_number{3}, widdershins_parent_number{0});
    expect_birth_links(layer, birth_token{0}, clockwise_number{15}, widdershins_number{11});
    expect_birth_links(layer, birth_token{1}, clockwise_number{8}, widdershins_number{12});
    expect_links(state, edge_id{11}, clockwise_number{to_token_number(0)}, widdershins_number{10});
    expect_links(state, edge_id{15}, clockwise_number{12}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{12}, clockwise_number{to_token_number(1)}, widdershins_number{15});
    expect_links(state, edge_id{8}, clockwise_number{9}, widdershins_number{to_token_number(1)});
    expect_links(state, edge_id{13}, clockwise_number{14}, widdershins_number{12});
    expect_links(state, edge_id{14}, clockwise_number{15}, widdershins_number{13});
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{13}));
    EXPECT_FALSE(skeleton_solver::detail::is_accepted(state, edge_id{14}));
}

// The arrivals 4 and 5 are a ring of two, struck on its own segment from 5 to 4. Nothing retires before the births
// link, so the second birth overwrites the first's writes to 5 and 4, which keep links to the second birth alone.
void check_on_wall_cut_on_a_ring_of_two()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    cut_on_wall_and_expect_tokens(state, layer,
                                  hand_wall_cut{.last = gap_last_number{5},
                                                .first = gap_first_number{4},
                                                .from = strike_from_number{5},
                                                .to = strike_to_number{4},
                                                .position = make_cut_position()});
    expect_birth_links(layer, birth_token{0}, clockwise_number{4}, widdershins_number{5});
    expect_birth_links(layer, birth_token{1}, clockwise_number{4}, widdershins_number{5});
    expect_links(state, edge_id{5}, clockwise_number{to_token_number(1)}, widdershins_number{4});
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{to_token_number(1)});
}

// 20: the segment from 8 to 9 was cut by an earlier split, leaving the piece from 8 to the cut and the piece from the
// birth 1 to 9. One arrival stands on the lone ring 10 and 11, which holds neither piece, and the other on the ring of
// 4, the birth 1 and 9. The strike lies behind the cut, where position alone would take the first piece, but the union
// of the two rings holds the second, which the cut takes.
void check_on_wall_piece_is_on_the_union_of_rings(union_row const& row)
{
    solver_state state = make_cut_six_ring_state();
    add_lone_ring(state);
    layer_links layer = make_cut_layer(clockwise_number{6}, widdershins_number{4});
    cut_on_wall_and_expect_tokens(state, layer,
                                  hand_wall_cut{.last = row.last,
                                                .first = row.first,
                                                .from = strike_from_number{8},
                                                .to = strike_to_number{9},
                                                .position = make_position_behind_cut()});
    expect_birth_links(layer, birth_token{2}, row.before_clockwise, widdershins_number{to_token_number(1)});
    expect_birth_links(layer, birth_token{3}, clockwise_number{9}, row.after_widdershins);
}

// Both successors are recorded, one on each arrival: the last arrival's clockwise side goes to the first birth, and the
// first departure's widdershins side to the second.
void check_on_wall_cut_records_both_successors()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    cut_hole_run_on_outer_wall(state, layer);
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{14, 0}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{13, 1}}));
}

// The cut is recorded on the first birth as a split's is: the struck wall, the merge's position, and the second birth
// opening the piece ahead of it.
void check_on_wall_cut_is_recorded_as_a_splits_is()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    cut_hole_run_on_outer_wall(state, layer);
    expect_division(layer, birth_token{0},
                    skeleton_solver::detail::division{
                        .wall = exterior_id{3}, .position = make_cut_position(), .after = birth_token{1}});
    EXPECT_EQ(layer.divisions.size(), 1U);
}
}
