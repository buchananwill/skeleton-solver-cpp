#include "interactive_demo_edit_rows.h"
#include "interactive_demo_picking_rows.h"
#include "interactive_demo_pointer_rows.h"
#include "interactive_demo_session_rows.h"

#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_tests::detail
{

[[nodiscard]] skeleton_solver_demo::session make_two_square_session();
[[nodiscard]] skeleton_solver_demo::session make_moved_preview_session();

std::vector<picking_row> make_input_picking_rows()
{
    skeleton_solver_demo::session const square = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::session const doubled = make_two_square_session();
    skeleton_solver_demo::session const stacked = skeleton_solver_demo::make_session(
        make_loops_input({{.vertices = {corner_a, corner_a, corner_c}, .weights = {}}}));
    skeleton_solver_demo::session const thin = skeleton_solver_demo::make_session(
        make_loops_input({{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 4}, {.x = 0.125, .y = 4}, {.x = 0.125, .y = 0}},
                           .weights = {}}}));
    return {
        {.name = "vertex_under_the_pointer", .shown = square, .pointer = corner_b, .expected = select_vertex(1)},
        {.name = "vertex_within_eight_points_beats_the_edge_that_is_nearer",
         .shown = square,
         .pointer = {.x = 0, .y = 0.07},
         .expected = select_vertex(0)},
        {.name = "edge_where_the_vertex_is_beyond_eight_points",
         .shown = square,
         .pointer = {.x = 0, .y = 0.09},
         .expected = select_edge(0)},
        {.name = "edge_within_eight_points",
         .shown = square,
         .pointer = {.x = -0.07, .y = 2},
         .expected = select_edge(0)},
        {.name = "closing_edge", .shown = square, .pointer = {.x = 2, .y = 0.05}, .expected = select_edge(3)},
        {.name = "nothing_beyond_eight_points", .shown = square, .pointer = {.x = -0.09, .y = 2}, .expected = {}},
        {.name = "nothing_in_the_middle", .shown = square, .pointer = {.x = 2, .y = 2}, .expected = {}},
        {.name = "tie_of_vertices_goes_to_the_lower_loop",
         .shown = doubled,
         .pointer = corner_c,
         .expected = select_vertex(2)},
        {.name = "tie_of_edges_goes_to_the_lower_loop",
         .shown = doubled,
         .pointer = {.x = 4, .y = 2},
         .expected = select_edge(2)},
        {.name = "tie_of_vertices_goes_to_the_lower_vertex",
         .shown = stacked,
         .pointer = corner_a,
         .expected = select_vertex(0)},
        {.name = "tie_of_edges_goes_to_the_lower_edge",
         .shown = thin,
         .pointer = {.x = 0.0625, .y = 2},
         .expected = select_edge(0)},
        {.name = "a_drag_in_progress_is_picked_where_it_is",
         .shown = make_moved_preview_session(),
         .pointer = {.x = 1, .y = 1},
         .expected = select_vertex(0)},
        {.name = "edge_running_far_beyond_the_canvas",
         .shown = skeleton_solver_demo::make_session(make_loops_input(
             {{.vertices = {{.x = 0, .y = far_beyond}, {.x = 0, .y = 0}, {.x = 4, .y = 0}}, .weights = {}}})),
         .pointer = {.x = 0.05, .y = 2},
         .expected = select_edge(0)},
        {.name = "edge_with_both_ends_far_beyond_the_canvas",
         .shown = skeleton_solver_demo::make_session(
             make_loops_input({{.vertices = {{.x = -far_beyond, .y = 0}, {.x = far_beyond, .y = 0}}, .weights = {}}})),
         .pointer = {.x = 2, .y = 0.05},
         .expected = select_edge(0)},
        {.name = "no_loops_hold_nothing",
         .shown = skeleton_solver_demo::make_session(skeleton_solver_demo::solve_input{}),
         .pointer = corner_a,
         .expected = {}},
    };
}

skeleton_solver_demo::session make_two_square_session()
{
    return skeleton_solver_demo::make_session(make_loops_input({make_square_loop({}), make_square_loop({})}));
}

skeleton_solver_demo::session make_moved_preview_session()
{
    skeleton_solver_demo::session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 1, .y = 1}));
    return shown;
}
}
