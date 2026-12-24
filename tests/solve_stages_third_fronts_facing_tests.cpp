#include "geometry_roles.h"
#include "merge_types.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "third_fronts.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::exterior_id;
using skeleton_solver::detail::facing_gap;
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::solver_state;

struct facing_row
{
    std::string name;
    solver_state state;
    std::vector<merge_gap> gaps;
    exterior_id wall;
    std::optional<int> expected; // the facing gap's index; absent where the meeting stays refused
};

void add_facing_rows();
void add_facing_bar_rows();
void check_facing(facing_row const& row);
// A gap whose walls alone are read: its arrivals name edge 8 and are never read.
[[nodiscard]] merge_gap make_walls_gap(clockwise_parent_number clockwise_wall,
                                       widdershins_parent_number widdershins_wall);
// Wall 0 of weight 2 and wall 3's basis (1, -1) / sqrt(2), so its normal is (-1, -1) / sqrt(2).
[[nodiscard]] solver_state make_diagonal_wall_state();
// The bar rows' state: the resolution 2^-30, whose square vanishes beside 1, and wall 3's basis (x, 1), so that the
// cosine of the gap direction (0, -1) against wall 3 is x exactly.
[[nodiscard]] solver_state make_bar_state(double x);
[[nodiscard]] std::optional<int> number_facing(std::optional<facing_gap> found);

void add_third_front_facing_rows()
{
    add_facing_rows();
    add_facing_bar_rows();
}

// Decisions 15 and 16 on the holed boundary, against wall 3, whose normal is (0, 1). Walls 1 and 4 run (1, 0), so
// their gap goes (0, -1) and faces; 5 and 7 are antiparallel, so theirs goes along 5, (0, 1), and is clear; 4 and 6
// are antiparallel along (1, 0), so theirs grazes; 0 and 1 take Cramer's (1, -1), which faces. Decision 16's worked
// gaps on E' are the first row: its two holes' bottoms stand as the hole's bottom, 4, with the outline's top, 1, which
// runs the same way, and the right wall of one hole with the left of the other as the hole's right, 5, and left, 7.
void add_facing_rows()
{
    solver_state const holed = make_linked_holed_state();
    solver_state const heavy_four =
        skeleton_solver::detail::make_solver_state(make_holed_boundary({1, 1, 1, 1, 2, 1, 1, 1}));
    merge_gap const facing = make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{1});
    merge_gap const clear = make_walls_gap(clockwise_parent_number{5}, widdershins_parent_number{7});
    merge_gap const grazing = make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{6});
    merge_gap const kernel = make_walls_gap(clockwise_parent_number{0}, widdershins_parent_number{1});
    std::vector<facing_row> const rows{
        {.name = "decision_sixteen_worked_gaps",
         .state = holed,
         .gaps = {clear, facing},
         .wall = exterior_id{3},
         .expected = 1},
        {.name = "one_facing_among_clear_gaps",
         .state = holed,
         .gaps = {clear, kernel, clear},
         .wall = exterior_id{3},
         .expected = 1},
        {.name = "none_facing", .state = holed, .gaps = {clear}, .wall = exterior_id{3}, .expected = std::nullopt},
        {.name = "two_facing",
         .state = holed,
         .gaps = {facing, kernel},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "grazing_gap_refuses_at_once",
         .state = holed,
         .gaps = {grazing, facing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "grazing_gap_after_the_facing_one_refuses",
         .state = holed,
         .gaps = {facing, grazing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "same_facing_walls_of_unequal_weight_have_no_direction",
         .state = heavy_four,
         .gaps = {facing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "gap_with_no_direction_refuses_before_a_facing_one",
         .state = heavy_four,
         .gaps = {facing, kernel},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        // Wall 0 of weight 2 gives (2, -1), which faces the normal (-1, -1) / sqrt(2); weights swapped, (1, -2) is
        // clear.
        {.name = "cramers_direction_weighs_each_wall",
         .state = make_diagonal_wall_state(),
         .gaps = {kernel},
         .wall = exterior_id{3},
         .expected = 0}};
    for (facing_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.facing." + row.name, [row] { check_facing(row); });
    }
}

// The facing cosine at both bars and on NaN. The gap of walls 2 and 7, (-1, 0), faces wall 3 at cosine -1 and follows
// the measured gap: where the measured gap grazes the meeting refuses, and where it is clear the follower is the one
// facing.
void add_facing_bar_rows()
{
    double const bar = 0x1p-30;
    double const past_bar = 0x1.0000000000001p-30;
    merge_gap const measured = make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{1});
    merge_gap const facing = make_walls_gap(clockwise_parent_number{2}, widdershins_parent_number{7});
    std::vector<facing_row> const rows{
        {.name = "cosine_at_minus_the_bar_grazes",
         .state = make_bar_state(-bar),
         .gaps = {measured, facing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "cosine_below_minus_the_bar_faces",
         .state = make_bar_state(-past_bar),
         .gaps = {measured},
         .wall = exterior_id{3},
         .expected = 0},
        {.name = "cosine_at_the_bar_grazes",
         .state = make_bar_state(bar),
         .gaps = {measured, facing},
         .wall = exterior_id{3},
         .expected = std::nullopt},
        {.name = "cosine_above_the_bar_is_clear",
         .state = make_bar_state(past_bar),
         .gaps = {measured, facing},
         .wall = exterior_id{3},
         .expected = 1},
        // Wall 5's basis is NaN, so the gap of 5 and 7 takes a NaN direction through Cramer's branch.
        {.name = "cosine_is_clear_nan",
         .state =
             make_state_with_wall_basis(make_linked_holed_state(), exterior_id{5}, point(not_a_number, not_a_number)),
         .gaps = {make_walls_gap(clockwise_parent_number{5}, widdershins_parent_number{7}),
                  make_walls_gap(clockwise_parent_number{4}, widdershins_parent_number{1})},
         .wall = exterior_id{3},
         .expected = 1}};
    for (facing_row const& row : rows)
    {
        add_test("skeleton.solve_stages.third_fronts.facing." + row.name, [row] { check_facing(row); });
    }
}

void check_facing(facing_row const& row)
{
    EXPECT_EQ(number_facing(skeleton_solver::detail::find_facing_gap(row.state, row.gaps, row.wall)), row.expected);
}

merge_gap make_walls_gap(clockwise_parent_number clockwise_wall, widdershins_parent_number widdershins_wall)
{
    return make_hand_merge_gap(gap_last_number{8}, gap_first_number{8}, clockwise_wall, widdershins_wall);
}

solver_state make_diagonal_wall_state()
{
    return make_state_with_wall_basis(
        skeleton_solver::detail::make_solver_state(make_holed_boundary({2, 1, 1, 1, 1, 1, 1, 1})), exterior_id{3},
        point(diagonal_unit, -diagonal_unit));
}

solver_state make_bar_state(double x)
{
    solver_state state = make_state_with_wall_basis(make_linked_holed_state(), exterior_id{3}, point(x, 1));
    state.tolerances.resolution = skeleton_solver::detail::sine_bar{0x1p-30};
    return state;
}

std::optional<int> number_facing(std::optional<facing_gap> found)
{
    return found.has_value() ? std::optional<int>{found->value} : std::nullopt;
}
}
