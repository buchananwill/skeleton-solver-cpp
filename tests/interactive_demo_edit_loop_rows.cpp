#include "interactive_demo_edit_rows.h"

#include <skeleton_solver/input_refusal.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::loop_index;
using skeleton_solver_demo::add_hole;
using skeleton_solver_demo::delete_hole;
using skeleton_solver_demo::hole_half_side;
using skeleton_solver_demo::input_loop;
using skeleton_solver_demo::reverse_loop;

// A triangle inside the square, apart from the other hole.
[[nodiscard]] input_loop make_hole_loop(double offset);

std::vector<edit_row> make_hole_rows()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    input_loop const first = make_hole_loop(0.5);
    input_loop const second = make_hole_loop(2.5);
    input_loop const unevenly_weighted{.vertices = {corner_a, corner_b, corner_c}, .weights = {1}};
    return {
        {.name = "add_a_hole_as_a_square_widdershins_after_the_last_loop",
         .start = make_loops_input({make_square_loop({1, 2, 3, 4}), first}),
         .change = add_hole{.half_side = hole_half_side{3}, .centre = {.x = 10, .y = 20}},
         .expected = make_loops_input(
             {make_square_loop({1, 2, 3, 4}),
              first,
              {.vertices = {{.x = 7, .y = 17}, {.x = 13, .y = 17}, {.x = 13, .y = 23}, {.x = 7, .y = 23}},
               .weights = {}}})},
        {.name = "add_a_hole_with_a_half_side_that_is_not_a_number",
         .start = make_square_input({}),
         .change = add_hole{.half_side = hole_half_side{not_a_number}, .centre = {.x = 10, .y = 20}},
         .expected = make_loops_input({make_square_loop({}),
                                       {.vertices = {{.x = not_a_number, .y = not_a_number},
                                                     {.x = not_a_number, .y = not_a_number},
                                                     {.x = not_a_number, .y = not_a_number},
                                                     {.x = not_a_number, .y = not_a_number}},
                                        .weights = {}}})},
        {.name = "add_a_hole_with_an_infinite_half_side",
         .start = make_square_input({}),
         .change = add_hole{.half_side = hole_half_side{infinity}, .centre = {.x = 10, .y = 20}},
         .expected = make_loops_input({make_square_loop({}),
                                       {.vertices = {{.x = -infinity, .y = -infinity},
                                                     {.x = infinity, .y = -infinity},
                                                     {.x = infinity, .y = infinity},
                                                     {.x = -infinity, .y = infinity}},
                                        .weights = {}}})},
        {.name = "add_a_hole_with_no_half_side_stacks_four_vertices_on_the_centre",
         .start = make_square_input({}),
         .change = add_hole{.half_side = hole_half_side{0}, .centre = {.x = 10, .y = 20}},
         .expected = make_loops_input(
             {make_square_loop({}),
              {.vertices = {{.x = 10, .y = 20}, {.x = 10, .y = 20}, {.x = 10, .y = 20}, {.x = 10, .y = 20}},
               .weights = {}}})},
        {.name = "add_a_hole_with_a_negative_half_side_turns_it_the_other_way",
         .start = make_square_input({}),
         .change = add_hole{.half_side = hole_half_side{-3}, .centre = {.x = 10, .y = 20}},
         .expected = make_loops_input(
             {make_square_loop({}),
              {.vertices = {{.x = 13, .y = 23}, {.x = 7, .y = 23}, {.x = 7, .y = 17}, {.x = 13, .y = 17}},
               .weights = {}}})},
        {.name = "delete_the_first_of_two_holes",
         .start = make_loops_input({make_square_loop({}), first, second}),
         .change = delete_hole{.loop = loop_index{1}},
         .expected = make_loops_input({make_square_loop({}), second})},
        {.name = "delete_a_hole_with_weights_of_the_wrong_length",
         .start = make_loops_input({make_square_loop({}), unevenly_weighted}),
         .change = delete_hole{.loop = loop_index{1}},
         .expected = make_square_input({})},
        {.name = "delete_loop_zero_never",
         .start = make_loops_input({make_square_loop({}), first}),
         .change = delete_hole{.loop = loop_index{0}},
         .expected = std::nullopt},
        {.name = "delete_a_hole_that_is_not_held",
         .start = make_loops_input({make_square_loop({}), first}),
         .change = delete_hole{.loop = loop_index{2}},
         .expected = std::nullopt},
        {.name = "delete_a_negative_hole",
         .start = make_loops_input({make_square_loop({}), first}),
         .change = delete_hole{.loop = loop_index{-1}},
         .expected = std::nullopt},
    };
}

std::vector<edit_row> make_reverse_rows()
{
    input_loop const hole = make_hole_loop(0.5);
    input_loop const pair{.vertices = {corner_a, corner_b}, .weights = {1, 2}};
    input_loop const triangle{.vertices = {corner_a, corner_b, corner_c}, .weights = {1, 2, 3}};
    input_loop const single{.vertices = {corner_a}, .weights = {5}};
    input_loop const empty{.vertices = {}, .weights = {}};
    return {
        {.name = "reverse_keeps_each_weight_on_its_wall",
         .start = make_square_input({1, 2, 3, 4}),
         .change = reverse_loop{.loop = loop_index{0}},
         .expected =
             make_loops_input({{.vertices = {corner_d, corner_c, corner_b, corner_a}, .weights = {3, 2, 1, 4}}})},
        {.name = "reverse_an_unweighted_loop_stays_unweighted",
         .start = make_square_input({}),
         .change = reverse_loop{.loop = loop_index{0}},
         .expected = make_loops_input({{.vertices = {corner_d, corner_c, corner_b, corner_a}, .weights = {}}})},
        {.name = "reverse_leaves_the_wrong_length_weights",
         .start = make_square_input({1, 2}),
         .change = reverse_loop{.loop = loop_index{0}},
         .expected = make_loops_input({{.vertices = {corner_d, corner_c, corner_b, corner_a}, .weights = {1, 2}}})},
        {.name = "reverse_two_vertices_keeps_the_weights",
         .start = make_loops_input({pair}),
         .change = reverse_loop{.loop = loop_index{0}},
         .expected = make_loops_input({{.vertices = {corner_b, corner_a}, .weights = {1, 2}}})},
        {.name = "reverse_three_weighted_vertices_keeps_each_weight_on_its_wall",
         .start = make_loops_input({triangle}),
         .change = reverse_loop{.loop = loop_index{0}},
         .expected = make_loops_input({{.vertices = {corner_c, corner_b, corner_a}, .weights = {2, 1, 3}}})},
        {.name = "reverse_a_weighted_loop_of_one_vertex_changes_nothing",
         .start = make_loops_input({single}),
         .change = reverse_loop{.loop = loop_index{0}},
         .expected = make_loops_input({single})},
        {.name = "reverse_a_loop_of_no_vertices_changes_nothing",
         .start = make_loops_input({empty}),
         .change = reverse_loop{.loop = loop_index{0}},
         .expected = make_loops_input({empty})},
        {.name = "reverse_a_hole",
         .start = make_loops_input({make_square_loop({}), hole}),
         .change = reverse_loop{.loop = loop_index{1}},
         .expected =
             make_loops_input({make_square_loop({}),
                               {.vertices = {hole.vertices[2], hole.vertices[1], hole.vertices[0]}, .weights = {}}})},
        {.name = "reverse_a_loop_that_is_not_held",
         .start = make_square_input({}),
         .change = reverse_loop{.loop = loop_index{1}},
         .expected = std::nullopt},
    };
}

input_loop make_hole_loop(double offset)
{
    return {
        .vertices = {{.x = offset, .y = offset}, {.x = offset, .y = offset + 1}, {.x = offset + 1, .y = offset + 1}},
        .weights = {}};
}
}
