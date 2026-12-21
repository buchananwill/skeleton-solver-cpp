#include "bisection.h"
#include "layer_links.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;

using before_widdershins_number = skeleton_solver::strong_value<struct before_widdershins_number_tag, int>;
using after_clockwise_number = skeleton_solver::strong_value<struct after_clockwise_number_tag, int>;

// A strike at a position, and the links of the two births it bears: the first's widdershins and the second's clockwise
// follow the piece the strike takes.
struct position_row
{
    std::string name;
    skeleton_solver::vector2 position;
    before_widdershins_number before_widdershins;
    after_clockwise_number after_clockwise;
};

void check_ring_decides_the_piece();
void check_position_decides_without_a_ring_piece(position_row const& row);
void check_position_decides_among_ring_pieces(position_row const& row);
void check_position_decides_when_no_ring_piece_holds();
void check_cut_of_another_wall_ends_the_walk();
void check_walk_is_bounded_by_the_cuts_recorded();
void check_walk_passes_more_than_sixty_four_cuts();
void strike_wall_three(solver_state& state, layer_links& layer, strike_instigator_number instigator,
                       skeleton_solver::vector2 position);
void add_cut_of_wall_three(layer_links& layer, birth_index before, birth_index after);
[[nodiscard]] layer_links make_cut_birth_layer();

void add_layer_link_strike_rows()
{
    add_test("skeleton.solve_stages.layer_links.strike.ring_decides_the_piece", check_ring_decides_the_piece);
    std::vector<position_row> const rows{{.name = "behind_cut_takes_the_piece_before_it",
                                          .position = make_position_behind_cut(),
                                          .before_widdershins = before_widdershins_number{8},
                                          .after_clockwise = after_clockwise_number{token_number(0)}},
                                         {.name = "past_cut_takes_the_piece_after_it",
                                          .position = make_position_past_cut(),
                                          .before_widdershins = before_widdershins_number{token_number(1)},
                                          .after_clockwise = after_clockwise_number{9}}};
    for (position_row const& row : rows)
    {
        add_test("skeleton.solve_stages.layer_links.strike.no_ring_piece." + row.name,
                 [row] { check_position_decides_without_a_ring_piece(row); });
    }
    for (position_row const& row : rows)
    {
        add_test("skeleton.solve_stages.layer_links.strike.two_ring_pieces." + row.name,
                 [row] { check_position_decides_among_ring_pieces(row); });
    }
    add_test("skeleton.solve_stages.layer_links.strike.none_on_the_ring_holds_it",
             check_position_decides_when_no_ring_piece_holds);
    add_test("skeleton.solve_stages.layer_links.strike.cut_of_another_wall_ends_the_walk",
             check_cut_of_another_wall_ends_the_walk);
    add_test("skeleton.solve_stages.layer_links.strike.walk_is_bounded_by_the_cuts_recorded",
             check_walk_is_bounded_by_the_cuts_recorded);
    add_test("skeleton.solve_stages.layer_links.strike.walk_passes_more_than_sixty_four_cuts",
             check_walk_passes_more_than_sixty_four_cuts);
}

// Bisector `instigator` strikes the segment of wall 3 from 8 to 9; the births are numbered by the caller's layer.
void strike_wall_three(solver_state& state, layer_links& layer, strike_instigator_number instigator,
                       skeleton_solver::vector2 position)
{
    std::size_t const first = layer.births.size();
    std::array<birth_token, 2> const tokens = skeleton_solver::detail::link_split(
        state, layer, make_wall_three_strike(instigator, strike_from_number{8}, strike_to_number{9}, position),
        {make_hand_bisection(clockwise_parent_number{1}, widdershins_parent_number{3}),
         make_hand_bisection(clockwise_parent_number{3}, widdershins_parent_number{0})});
    EXPECT_EQ(static_cast<std::size_t>(tokens[0].value), first);
    EXPECT_EQ(static_cast<std::size_t>(tokens[1].value), first + 1);
}

void add_cut_of_wall_three(layer_links& layer, birth_index before, birth_index after)
{
    add_hand_division(layer, before,
                      hand_division{.wall = exterior_id{3}, .position = make_cut_position(), .after = after});
}

// The births 0 and 1 of a split of the six ring, as they stand in a ring through 4: the cut is at x = 1.
layer_links make_cut_birth_layer()
{
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(1)},
                                     .widdershins = widdershins_number{8}},
                                    {.clockwise_parent = clockwise_parent_number{3},
                                     .widdershins_parent = widdershins_parent_number{0},
                                     .clockwise = clockwise_number{9},
                                     .widdershins = widdershins_number{token_number(0)}}});
    add_cut_of_wall_three(layer, birth_index{0}, birth_index{1});
    return layer;
}

// 60: the segment from 8 to 9 was cut by an earlier split, leaving the piece from 8 to the cut and the piece from the
// birth 1 to 9. The striker 4 stands on the ring of the second piece alone, and takes it though it lies behind the cut
// along the wall, which by position would be the first piece's.
void check_ring_decides_the_piece()
{
    solver_state state = make_cut_six_ring_state();
    layer_links layer = make_cut_layer();
    strike_wall_three(state, layer, strike_instigator_number{4}, make_position_behind_cut());
    expect_birth_links(layer, birth_index{2}, clockwise_number{token_number(1)}, widdershins_number{token_number(1)});
    expect_birth_links(layer, birth_index{3}, clockwise_number{9}, widdershins_number{9});
    expect_birth_links(layer, birth_index{1}, clockwise_number{token_number(2)}, widdershins_number{token_number(2)});
    expect_links(state, edge_id{9}, clockwise_number{token_number(3)}, widdershins_number{token_number(3)});
    expect_links(state, edge_id{8}, clockwise_number{token_number(0)}, widdershins_number{7});
    expect_links(state, edge_id{4}, clockwise_number{-1}, widdershins_number{-1});
}

// The striker 10 is on a ring of its own, with neither piece, so the position along the wall chooses: behind the cut is
// the piece before it, and past it the piece after.
void check_position_decides_without_a_ring_piece(position_row const& row)
{
    solver_state state = make_cut_six_ring_state();
    add_lone_ring(state);
    layer_links layer = make_cut_layer();
    strike_wall_three(state, layer, strike_instigator_number{10}, row.position);
    expect_birth_links(layer, birth_index{2}, clockwise_number{11}, widdershins_number{row.before_widdershins.value});
    expect_birth_links(layer, birth_index{3}, clockwise_number{row.after_clockwise.value}, widdershins_number{11});
}

// The striker 10 stands on a ring through both pieces' starts, 8 and the birth 1, so the position chooses between them.
void check_position_decides_among_ring_pieces(position_row const& row)
{
    solver_state state = make_cut_six_ring_state();
    add_lone_ring(state);
    set_links(state, edge_id{10}, clockwise_number{8}, widdershins_number{9});
    set_links(state, edge_id{8}, clockwise_number{token_number(0)}, widdershins_number{10});
    set_links(state, edge_id{9}, clockwise_number{10}, widdershins_number{token_number(1)});
    layer_links layer = make_cut_birth_layer();
    strike_wall_three(state, layer, strike_instigator_number{10}, row.position);
    expect_birth_links(layer, birth_index{2}, clockwise_number{8}, widdershins_number{row.before_widdershins.value});
    expect_birth_links(layer, birth_index{3}, clockwise_number{row.after_clockwise.value}, widdershins_number{9});
}

// Two cuts make three pieces and the striker's ring holds the first two. The position lies past both cuts, so neither
// holds it, and the piece after them does, though that piece is not on the ring.
void check_position_decides_when_no_ring_piece_holds()
{
    solver_state state = make_cut_six_ring_state();
    add_lone_ring(state);
    set_links(state, edge_id{10}, clockwise_number{8}, widdershins_number{token_number(2)});
    set_links(state, edge_id{8}, clockwise_number{token_number(0)}, widdershins_number{10});
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(1)},
                                     .widdershins = widdershins_number{8}},
                                    {.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(2)},
                                     .widdershins = widdershins_number{token_number(0)}},
                                    {.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{10},
                                     .widdershins = widdershins_number{token_number(1)}},
                                    {.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{9},
                                     .widdershins = widdershins_number{token_number(2)}}});
    add_hand_division(
        layer, birth_index{0},
        hand_division{.wall = exterior_id{3}, .position = make_position_behind_cut(), .after = birth_index{1}});
    add_cut_of_wall_three(layer, birth_index{2}, birth_index{3});
    strike_wall_three(state, layer, strike_instigator_number{10}, make_position_past_cut());
    expect_birth_links(layer, birth_index{4}, clockwise_number{8}, widdershins_number{token_number(3)});
    expect_birth_links(layer, birth_index{5}, clockwise_number{9}, widdershins_number{token_number(2)});
}

// A cut of another wall is no cut of this segment: the walk ends at it and the segment is one piece, from 8 to 9.
void check_cut_of_another_wall_ends_the_walk()
{
    solver_state state = make_cut_six_ring_state();
    add_lone_ring(state);
    layer_links layer = make_cut_layer();
    add_hand_division(layer, birth_index{0},
                      hand_division{.wall = exterior_id{2}, .position = make_cut_position(), .after = birth_index{1}});
    strike_wall_three(state, layer, strike_instigator_number{10}, make_position_behind_cut());
    expect_birth_links(layer, birth_index{2}, clockwise_number{11}, widdershins_number{8});
    expect_birth_links(layer, birth_index{3}, clockwise_number{9}, widdershins_number{11});
}

// DIFF-71: broken links make a cycle of cuts, the birth 1 running on to the birth 0 again. The walk takes one hop, as
// the layer records one cut, and the segment ends at 9; upstream's 64 hops would give 63 more pieces from the birth 1,
// and a position behind the cut would take the first of them, ending at the birth 0.
void check_walk_is_bounded_by_the_cuts_recorded()
{
    solver_state state = make_linked_six_ring_state();
    set_links(state, edge_id{8}, clockwise_number{token_number(0)}, widdershins_number{7});
    set_links(state, edge_id{9}, clockwise_number{4}, widdershins_number{8});
    add_lone_ring(state);
    set_links(state, edge_id{10}, clockwise_number{token_number(1)}, widdershins_number{9});
    layer_links layer = make_layer({{.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(1)},
                                     .widdershins = widdershins_number{8}},
                                    {.clockwise_parent = clockwise_parent_number{1},
                                     .widdershins_parent = widdershins_parent_number{3},
                                     .clockwise = clockwise_number{token_number(0)},
                                     .widdershins = widdershins_number{token_number(0)}}});
    add_cut_of_wall_three(layer, birth_index{0}, birth_index{1});
    strike_wall_three(state, layer, strike_instigator_number{10}, make_position_behind_cut());
    expect_birth_links(layer, birth_index{2}, clockwise_number{token_number(1)}, widdershins_number{token_number(1)});
    expect_birth_links(layer, birth_index{3}, clockwise_number{9}, widdershins_number{9});
}

// A sound walk passes each cut once: 66 earlier cuts of the segment, more than upstream's 64 hops, still end at 9, and
// the striker's ring holds the last piece alone.
void check_walk_passes_more_than_sixty_four_cuts()
{
    constexpr int cuts = 66;
    solver_state state = make_linked_six_ring_state();
    set_links(state, edge_id{8}, clockwise_number{token_number(0)}, widdershins_number{7});
    add_lone_ring(state);
    int const last_birth = 2 * cuts - 1;
    set_links(state, edge_id{10}, clockwise_number{token_number(last_birth)}, widdershins_number{9});
    set_links(state, edge_id{9}, clockwise_number{10}, widdershins_number{token_number(last_birth)});
    std::vector<hand_birth> births;
    for (int cut = 0; cut < cuts; ++cut)
    {
        int const next_before = cut + 1 < cuts ? token_number(2 * cut + 2) : 9;
        births.push_back({.clockwise_parent = clockwise_parent_number{1},
                          .widdershins_parent = widdershins_parent_number{3},
                          .clockwise = clockwise_number{-1},
                          .widdershins = widdershins_number{-1}});
        births.push_back({.clockwise_parent = clockwise_parent_number{1},
                          .widdershins_parent = widdershins_parent_number{3},
                          .clockwise = clockwise_number{next_before},
                          .widdershins = widdershins_number{-1}});
    }
    layer_links layer = make_layer(births);
    for (int cut = 0; cut < cuts; ++cut)
    {
        add_cut_of_wall_three(layer, birth_index{2 * cut}, birth_index{2 * cut + 1});
    }
    strike_wall_three(state, layer, strike_instigator_number{10}, make_position_past_cut());
    expect_birth_links(layer, birth_index{2 * cuts}, clockwise_number{token_number(last_birth)},
                       widdershins_number{token_number(last_birth)});
    expect_birth_links(layer, birth_index{2 * cuts + 1}, clockwise_number{9}, widdershins_number{9});
}
}
