#include "edge_queries.h"
#include "layer_links.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <string>
#include <vector>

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

// The gap's arrivals, where the strike lies along the cut segment, and the links of the births, whose other sides
// follow the second piece.
struct union_row
{
    std::string name;
    gap_last_number last;
    gap_first_number first;
    skeleton_solver::vector2 position;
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
                                       .position = make_position_behind_cut(),
                                       .before_clockwise = clockwise_number{11},
                                       .after_widdershins = widdershins_number{9}},
                                      {.name = "ring_through_the_last_arrival",
                                       .last = gap_last_number{4},
                                       .first = gap_first_number{10},
                                       .position = make_position_behind_cut(),
                                       .before_clockwise = clockwise_number{to_token_number(1)},
                                       .after_widdershins = widdershins_number{11}},
                                      {.name = "last_arrival_on_the_first_piece",
                                       .last = gap_last_number{7},
                                       .first = gap_first_number{4},
                                       .position = make_position_past_cut(),
                                       .before_clockwise = clockwise_number{8},
                                       .after_widdershins = widdershins_number{9}},
                                      {.name = "first_departure_on_the_first_piece",
                                       .last = gap_last_number{4},
                                       .first = gap_first_number{7},
                                       .position = make_position_past_cut(),
                                       .before_clockwise = clockwise_number{to_token_number(1)},
                                       .after_widdershins = widdershins_number{6}}};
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

// The facing gap's walls are 1 and 0, the births' parents beside the struck wall 3.
void cut_on_wall_and_expect_tokens(solver_state& state, layer_links& layer, hand_wall_cut cut)
{
    std::size_t const first = layer.births.size();
    expect_cut_tokens(skeleton_solver::detail::link_merge_gap_on_wall(
                          state, layer,
                          skeleton_solver::detail::wall_cut{.gap = make_hand_merge_gap(cut.last, cut.first,
                                                                                       clockwise_parent_number{1},
                                                                                       widdershins_parent_number{0}),
                                                            .segment = make_wall_three_segment(cut.from, cut.to),
                                                            .position = cut.position},
                          make_wall_three_cut_bisections()),
                      first);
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

// 19: the arrivals stay unretired, since the merge retires them after bearing.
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

// With nothing retired before the births link, the second birth's writes to 5 and 4 overwrite the first's.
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

// 20: the union of the arrivals' rings must take the piece from the birth 1, alone where one ring holds neither piece
// and by the strike's position where each ring holds one.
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
                                                .position = row.position});
    expect_birth_links(layer, birth_token{2}, row.before_clockwise, widdershins_number{to_token_number(1)});
    expect_birth_links(layer, birth_token{3}, clockwise_number{9}, row.after_widdershins);
}

void check_on_wall_cut_records_both_successors()
{
    solver_state state = make_linked_holed_state();
    layer_links layer;
    cut_hole_run_on_outer_wall(state, layer);
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{14, 0}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{13, 1}}));
}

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
