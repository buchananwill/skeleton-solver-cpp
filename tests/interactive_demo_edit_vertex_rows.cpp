#include "interactive_demo_edit_rows.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::input_edge_index;
using skeleton_solver::input_vertex_index;
using skeleton_solver::loop_index;
using skeleton_solver::vector2;
using skeleton_solver_demo::delete_vertex;
using skeleton_solver_demo::input_loop;
using skeleton_solver_demo::insert_vertex;
using skeleton_solver_demo::move_vertex;

std::vector<edit_row> make_move_rows()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    vector2 const moved{.x = 5, .y = 6};
    vector2 const unrepaired{.x = std::numeric_limits<double>::quiet_NaN(), .y = infinity};
    return {
        {.name = "move_a_vertex",
         .start = make_square_input({1, 2, 3, 4}),
         .change = move_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{2}}, .position = moved},
         .expected = make_loops_input({{.vertices = {corner_a, corner_b, moved, corner_d}, .weights = {1, 2, 3, 4}}})},
        {.name = "move_to_a_point_that_is_never_repaired",
         .start = make_square_input({}),
         .change =
             move_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{0}}, .position = unrepaired},
         .expected = make_loops_input({{.vertices = {unrepaired, corner_b, corner_c, corner_d}, .weights = {}}})},
        {.name = "move_in_a_loop_that_is_not_held",
         .start = make_square_input({}),
         .change = move_vertex{.vertex = {.loop = loop_index{1}, .vertex = input_vertex_index{0}}, .position = moved},
         .expected = std::nullopt},
        {.name = "move_a_vertex_beyond_the_last",
         .start = make_square_input({}),
         .change = move_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{4}}, .position = moved},
         .expected = std::nullopt},
        {.name = "move_a_negative_vertex",
         .start = make_square_input({}),
         .change = move_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{-1}}, .position = moved},
         .expected = std::nullopt},
        {.name = "move_in_a_negative_loop",
         .start = make_square_input({}),
         .change = move_vertex{.vertex = {.loop = loop_index{-1}, .vertex = input_vertex_index{0}}, .position = moved},
         .expected = std::nullopt},
    };
}

std::vector<edit_row> make_insert_rows()
{
    vector2 const inserted{.x = 1, .y = 5};
    input_loop const single{.vertices = {corner_a}, .weights = {}};
    input_loop const weighted_single{.vertices = {corner_a}, .weights = {7}};
    input_loop const empty{.vertices = {}, .weights = {}};
    return {
        {.name = "insert_after_the_first_vertex_of_the_edge",
         .start = make_square_input({}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{1}}, .position = inserted},
         .expected =
             make_loops_input({{.vertices = {corner_a, corner_b, inserted, corner_c, corner_d}, .weights = {}}})},
        {.name = "insert_gives_both_halves_the_weight",
         .start = make_square_input({1, 2, 3, 4}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{1}}, .position = inserted},
         .expected = make_loops_input(
             {{.vertices = {corner_a, corner_b, inserted, corner_c, corner_d}, .weights = {1, 2, 2, 3, 4}}})},
        {.name = "insert_on_the_closing_edge_appends",
         .start = make_square_input({1, 2, 3, 4}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{3}}, .position = inserted},
         .expected = make_loops_input(
             {{.vertices = {corner_a, corner_b, corner_c, corner_d, inserted}, .weights = {1, 2, 3, 4, 4}}})},
        {.name = "insert_leaves_the_wrong_length_weights",
         .start = make_square_input({1, 2}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{0}}, .position = inserted},
         .expected =
             make_loops_input({{.vertices = {corner_a, inserted, corner_b, corner_c, corner_d}, .weights = {1, 2}}})},
        {.name = "insert_on_an_edge_beyond_the_last",
         .start = make_square_input({}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{4}}, .position = inserted},
         .expected = std::nullopt},
        {.name = "insert_in_a_loop_that_is_not_held",
         .start = make_square_input({}),
         .change = insert_vertex{.edge = {.loop = loop_index{2}, .edge = input_edge_index{0}}, .position = inserted},
         .expected = std::nullopt},
        {.name = "insert_on_a_loop_of_one_vertex_takes_its_one_edge",
         .start = make_loops_input({single}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{0}}, .position = inserted},
         .expected = make_loops_input({{.vertices = {corner_a, inserted}, .weights = {}}})},
        {.name = "insert_on_a_weighted_loop_of_one_vertex_gives_both_halves_the_weight",
         .start = make_loops_input({weighted_single}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{0}}, .position = inserted},
         .expected = make_loops_input({{.vertices = {corner_a, inserted}, .weights = {7, 7}}})},
        {.name = "insert_on_a_loop_of_no_vertices_names_no_edge",
         .start = make_loops_input({empty}),
         .change = insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{0}}, .position = inserted},
         .expected = std::nullopt},
    };
}

std::vector<edit_row> make_delete_rows()
{
    input_loop const pair{.vertices = {corner_a, corner_b}, .weights = {7, 8}};
    input_loop const single{.vertices = {corner_a}, .weights = {7}};
    return {
        {.name = "delete_erases_the_weight_of_the_edge_leaving_it",
         .start = make_square_input({1, 2, 3, 4}),
         .change = delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{2}}},
         .expected = make_loops_input({{.vertices = {corner_a, corner_b, corner_d}, .weights = {1, 2, 4}}})},
        {.name = "delete_the_first_vertex",
         .start = make_square_input({1, 2, 3, 4}),
         .change = delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{0}}},
         .expected = make_loops_input({{.vertices = {corner_b, corner_c, corner_d}, .weights = {2, 3, 4}}})},
        {.name = "delete_from_an_unweighted_loop",
         .start = make_square_input({}),
         .change = delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{3}}},
         .expected = make_loops_input({{.vertices = {corner_a, corner_b, corner_c}, .weights = {}}})},
        {.name = "delete_leaves_the_wrong_length_weights",
         .start = make_square_input({1, 2}),
         .change = delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{1}}},
         .expected = make_loops_input({{.vertices = {corner_a, corner_c, corner_d}, .weights = {1, 2}}})},
        {.name = "delete_below_three_vertices",
         .start = make_loops_input({pair}),
         .change = delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{1}}},
         .expected = make_loops_input({{.vertices = {corner_a}, .weights = {7}}})},
        {.name = "delete_never_below_one_vertex",
         .start = make_loops_input({single}),
         .change = delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{0}}},
         .expected = std::nullopt},
        {.name = "delete_a_vertex_beyond_the_last",
         .start = make_square_input({}),
         .change = delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{4}}},
         .expected = std::nullopt},
        {.name = "delete_in_a_loop_that_is_not_held",
         .start = make_square_input({}),
         .change = delete_vertex{.vertex = {.loop = loop_index{1}, .vertex = input_vertex_index{0}}},
         .expected = std::nullopt},
    };
}
}
