#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::input_edge_index;
using skeleton_solver::input_vertex_index;
using skeleton_solver::loop_index;
using skeleton_solver_demo::loop_edge;
using skeleton_solver_demo::loop_vertex;
using skeleton_solver_demo::session;

[[nodiscard]] session make_session_selecting(skeleton_solver_demo::solve_input const& input,
                                             skeleton_solver_demo::selection chosen);
[[nodiscard]] skeleton_solver_demo::solve_input make_holed_input(int holes);
[[nodiscard]] skeleton_solver_demo::edit make_delete_vertex(int vertex);
[[nodiscard]] skeleton_solver_demo::edit make_insert_on_edge(int edge);
[[nodiscard]] skeleton_solver_demo::selection make_vertex(int loop, int vertex);
[[nodiscard]] skeleton_solver_demo::selection make_edge(int loop, int edge);
void check_graph_selection_cleared_by_an_edit();
void check_graph_selection_kept_by_an_edit_that_changes_nothing();
void check_input_selection_kept_while_held();
void check_inserted_vertex_selected();
void check_deleted_vertex_cleared();
void check_vertices_above_a_deleted_one_follow_it();
void check_edges_above_a_deleted_vertex_follow_it();
void check_reversed_loop_maps_each_index();
void check_deleted_hole_clears_its_selection();
void check_holes_above_a_deleted_one_follow_it();
void check_undo_clears_what_the_earlier_input_lacks();
void check_undo_clears_a_graph_selection();
void check_undo_of_an_insert_clears_the_inserted_vertex();
void check_undo_of_a_delete_gives_the_indices_back();
void check_undo_of_a_deleted_hole_gives_the_loops_back();
void check_undo_and_redo_of_a_reverse_map_the_indices();
void check_redo_follows_the_edit_forward();
void check_history_without_its_edits_clears_the_selection();

void add_kept_selection_rows()
{
    add_test("skeleton.interactive_demo.session.kept_graph_selection_cleared_by_an_edit",
             check_graph_selection_cleared_by_an_edit);
    add_test("skeleton.interactive_demo.session.kept_graph_selection_kept_where_nothing_changes",
             check_graph_selection_kept_by_an_edit_that_changes_nothing);
    add_test("skeleton.interactive_demo.session.kept_input_selection_kept_while_held",
             check_input_selection_kept_while_held);
    add_test("skeleton.interactive_demo.session.kept_inserted_vertex_selected", check_inserted_vertex_selected);
    add_test("skeleton.interactive_demo.session.kept_deleted_vertex_cleared", check_deleted_vertex_cleared);
    add_test("skeleton.interactive_demo.session.kept_vertices_above_a_deleted_one_follow_it",
             check_vertices_above_a_deleted_one_follow_it);
    add_test("skeleton.interactive_demo.session.kept_edges_above_a_deleted_vertex_follow_it",
             check_edges_above_a_deleted_vertex_follow_it);
    add_test("skeleton.interactive_demo.session.kept_reversed_loop_maps_each_index",
             check_reversed_loop_maps_each_index);
    add_test("skeleton.interactive_demo.session.kept_deleted_hole_clears_its_selection",
             check_deleted_hole_clears_its_selection);
    add_test("skeleton.interactive_demo.session.kept_holes_above_a_deleted_one_follow_it",
             check_holes_above_a_deleted_one_follow_it);
    add_test("skeleton.interactive_demo.session.kept_undo_clears_what_the_earlier_input_lacks",
             check_undo_clears_what_the_earlier_input_lacks);
    add_test("skeleton.interactive_demo.session.kept_undo_clears_a_graph_selection",
             check_undo_clears_a_graph_selection);
    add_test("skeleton.interactive_demo.session.kept_undo_of_an_insert_clears_the_inserted_vertex",
             check_undo_of_an_insert_clears_the_inserted_vertex);
    add_test("skeleton.interactive_demo.session.kept_undo_of_a_delete_gives_the_indices_back",
             check_undo_of_a_delete_gives_the_indices_back);
    add_test("skeleton.interactive_demo.session.kept_undo_of_a_deleted_hole_gives_the_loops_back",
             check_undo_of_a_deleted_hole_gives_the_loops_back);
    add_test("skeleton.interactive_demo.session.kept_undo_and_redo_of_a_reverse_map_the_indices",
             check_undo_and_redo_of_a_reverse_map_the_indices);
    add_test("skeleton.interactive_demo.session.kept_redo_follows_the_edit_forward",
             check_redo_follows_the_edit_forward);
    add_test("skeleton.interactive_demo.session.kept_history_without_its_edits_clears_the_selection",
             check_history_without_its_edits_clears_the_selection);
}

session make_session_selecting(skeleton_solver_demo::solve_input const& input, skeleton_solver_demo::selection chosen)
{
    session shown = skeleton_solver_demo::make_session(input);
    skeleton_solver_demo::select_element(shown, chosen);
    return shown;
}

// An outline and this many holes, which are loops 0 and from 1.
skeleton_solver_demo::solve_input make_holed_input(int holes)
{
    std::vector<skeleton_solver_demo::input_loop> loops{make_square_loop({})};
    for (int hole = 0; hole < holes; ++hole)
    {
        loops.push_back(make_square_loop({}));
    }
    return make_loops_input(std::move(loops));
}

skeleton_solver_demo::edit make_delete_vertex(int vertex)
{
    return skeleton_solver_demo::delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{vertex}}};
}

skeleton_solver_demo::edit make_insert_on_edge(int edge)
{
    return skeleton_solver_demo::insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{edge}},
                                               .position = {.x = 2, .y = 4}};
}

skeleton_solver_demo::selection make_vertex(int loop, int vertex)
{
    return loop_vertex{.loop = loop_index{loop}, .vertex = input_vertex_index{vertex}};
}

skeleton_solver_demo::selection make_edge(int loop, int edge)
{
    return loop_edge{.loop = loop_index{loop}, .edge = input_edge_index{edge}};
}

void check_graph_selection_cleared_by_an_edit()
{
    session node = make_session_selecting(make_square_input({}), skeleton_solver::node_id{3});
    skeleton_solver_demo::make_edit(node, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(node.selected), "none");
    session edge = make_session_selecting(make_square_input({}), skeleton_solver::edge_id{4});
    skeleton_solver_demo::make_edit(edge, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(edge.selected), "none");
}

// An edit that names nothing and one that leaves the text as it was change no input.
void check_graph_selection_kept_by_an_edit_that_changes_nothing()
{
    session shown = make_session_selecting(make_square_input({}), skeleton_solver::node_id{3});
    skeleton_solver_demo::make_edit(shown, make_move(9, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(shown.selected), "node 3");
    skeleton_solver_demo::make_edit(
        shown, skeleton_solver_demo::set_winding{.value = skeleton_solver::winding_policy::normalise});
    EXPECT_EQ(describe_selection(shown.selected), "node 3");
}

void check_input_selection_kept_while_held()
{
    session shown = make_session_selecting(make_square_input({}), make_vertex(0, 2));
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
    skeleton_solver_demo::select_element(shown, make_edge(0, 1));
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 7, .y = 8}));
    EXPECT_EQ(describe_selection(shown.selected), "edge 0 1");
    skeleton_solver_demo::select_element(shown, loop_index{0});
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 9, .y = 10}));
    EXPECT_EQ(describe_selection(shown.selected), "loop 0");
}

// Inserting on edge 1 puts the vertex at index 2, whatever was selected.
void check_inserted_vertex_selected()
{
    session shown = make_session_selecting(make_square_input({}), skeleton_solver::node_id{3});
    skeleton_solver_demo::make_edit(shown, make_insert_on_edge(1));
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
}

void check_deleted_vertex_cleared()
{
    session shown = make_session_selecting(make_square_input({}), make_vertex(0, 1));
    skeleton_solver_demo::make_edit(shown, make_delete_vertex(1));
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

// The square has four vertices: deleting vertex 1 leaves the one below it where it was and brings those above it down.
void check_vertices_above_a_deleted_one_follow_it()
{
    session below = make_session_selecting(make_square_input({}), make_vertex(0, 0));
    skeleton_solver_demo::make_edit(below, make_delete_vertex(1));
    EXPECT_EQ(describe_selection(below.selected), "vertex 0 0");
    session above = make_session_selecting(make_square_input({}), make_vertex(0, 3));
    skeleton_solver_demo::make_edit(above, make_delete_vertex(1));
    EXPECT_EQ(describe_selection(above.selected), "vertex 0 2");
    session other_loop = make_session_selecting(make_holed_input(1), make_vertex(1, 3));
    skeleton_solver_demo::make_edit(other_loop, make_delete_vertex(1));
    EXPECT_EQ(describe_selection(other_loop.selected), "vertex 1 3");
}

// The edge leaving the deleted vertex is joined to the one entering it (demo 19), so it is the one that is gone.
void check_edges_above_a_deleted_vertex_follow_it()
{
    session entering = make_session_selecting(make_square_input({}), make_edge(0, 0));
    skeleton_solver_demo::make_edit(entering, make_delete_vertex(1));
    EXPECT_EQ(describe_selection(entering.selected), "edge 0 0");
    session leaving = make_session_selecting(make_square_input({}), make_edge(0, 1));
    skeleton_solver_demo::make_edit(leaving, make_delete_vertex(1));
    EXPECT_EQ(describe_selection(leaving.selected), "none");
    session above = make_session_selecting(make_square_input({}), make_edge(0, 3));
    skeleton_solver_demo::make_edit(above, make_delete_vertex(1));
    EXPECT_EQ(describe_selection(above.selected), "edge 0 2");
}

// Of four vertices, vertex j becomes 3 - j and edge j becomes (2 - j) mod 4 (demo 22).
void check_reversed_loop_maps_each_index()
{
    skeleton_solver_demo::edit const reverse = skeleton_solver_demo::reverse_loop{.loop = loop_index{0}};
    session vertex = make_session_selecting(make_square_input({}), make_vertex(0, 1));
    skeleton_solver_demo::make_edit(vertex, reverse);
    EXPECT_EQ(describe_selection(vertex.selected), "vertex 0 2");
    session first_edge = make_session_selecting(make_square_input({}), make_edge(0, 0));
    skeleton_solver_demo::make_edit(first_edge, reverse);
    EXPECT_EQ(describe_selection(first_edge.selected), "edge 0 2");
    session last_edge = make_session_selecting(make_square_input({}), make_edge(0, 3));
    skeleton_solver_demo::make_edit(last_edge, reverse);
    EXPECT_EQ(describe_selection(last_edge.selected), "edge 0 3");
    session hole_vertex = make_session_selecting(make_holed_input(1), make_vertex(1, 1));
    skeleton_solver_demo::make_edit(hole_vertex, reverse);
    EXPECT_EQ(describe_selection(hole_vertex.selected), "vertex 1 1");
}

void check_deleted_hole_clears_its_selection()
{
    skeleton_solver_demo::edit const delete_hole = skeleton_solver_demo::delete_hole{.loop = loop_index{1}};
    session hole_edge = make_session_selecting(make_holed_input(1), make_edge(1, 2));
    skeleton_solver_demo::make_edit(hole_edge, delete_hole);
    EXPECT_EQ(describe_selection(hole_edge.selected), "none");
    session hole_loop = make_session_selecting(make_holed_input(1), loop_index{1});
    skeleton_solver_demo::make_edit(hole_loop, delete_hole);
    EXPECT_EQ(describe_selection(hole_loop.selected), "none");
    session outline = make_session_selecting(make_holed_input(1), loop_index{0});
    skeleton_solver_demo::make_edit(outline, delete_hole);
    EXPECT_EQ(describe_selection(outline.selected), "loop 0");
}

// Deleting hole 1 of two brings hole 2 down to 1, whatever of it is selected.
void check_holes_above_a_deleted_one_follow_it()
{
    skeleton_solver_demo::edit const delete_hole = skeleton_solver_demo::delete_hole{.loop = loop_index{1}};
    session loop = make_session_selecting(make_holed_input(2), loop_index{2});
    skeleton_solver_demo::make_edit(loop, delete_hole);
    EXPECT_EQ(describe_selection(loop.selected), "loop 1");
    session vertex = make_session_selecting(make_holed_input(2), make_vertex(2, 3));
    skeleton_solver_demo::make_edit(vertex, delete_hole);
    EXPECT_EQ(describe_selection(vertex.selected), "vertex 1 3");
    session edge = make_session_selecting(make_holed_input(2), make_edge(2, 3));
    skeleton_solver_demo::make_edit(edge, delete_hole);
    EXPECT_EQ(describe_selection(edge.selected), "edge 1 3");
}

// A hole added and selected is gone from the input that undo returns to.
void check_undo_clears_what_the_earlier_input_lacks()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(shown,
                                    skeleton_solver_demo::add_hole{.half_side = skeleton_solver_demo::hole_half_side{1},
                                                                   .centre = {.x = 2, .y = 2}});
    skeleton_solver_demo::select_element(shown, make_vertex(1, 0));
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "none");
    skeleton_solver_demo::select_element(shown, make_vertex(0, 0));
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 0");
}

void check_undo_clears_a_graph_selection()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::select_element(shown, skeleton_solver::edge_id{4});
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

// Inserting on edge 1 puts a vertex at 2 and moves the old vertex 3 to 4, so undo takes the one and returns the other.
void check_undo_of_an_insert_clears_the_inserted_vertex()
{
    session inserted = make_session_selecting(make_square_input({}), skeleton_solver::node_id{3});
    skeleton_solver_demo::make_edit(inserted, make_insert_on_edge(1));
    skeleton_solver_demo::undo_edit(inserted);
    EXPECT_EQ(describe_selection(inserted.selected), "none");
    session moved = make_session_selecting(make_square_input({}), skeleton_solver::node_id{3});
    skeleton_solver_demo::make_edit(moved, make_insert_on_edge(1));
    skeleton_solver_demo::select_element(moved, make_vertex(0, 4));
    skeleton_solver_demo::undo_edit(moved);
    EXPECT_EQ(describe_selection(moved.selected), "vertex 0 3");
    session edge = make_session_selecting(make_square_input({}), skeleton_solver::node_id{3});
    skeleton_solver_demo::make_edit(edge, make_insert_on_edge(1));
    skeleton_solver_demo::select_element(edge, make_edge(0, 3));
    skeleton_solver_demo::undo_edit(edge);
    EXPECT_EQ(describe_selection(edge.selected), "edge 0 2");
}

void check_undo_of_a_delete_gives_the_indices_back()
{
    session shown = make_session_selecting(make_square_input({}), make_vertex(0, 3));
    skeleton_solver_demo::make_edit(shown, make_delete_vertex(1));
    ASSERT_EQ(describe_selection(shown.selected), "vertex 0 2");
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 3");
}

void check_undo_of_a_deleted_hole_gives_the_loops_back()
{
    session shown = make_session_selecting(make_holed_input(2), make_vertex(2, 3));
    skeleton_solver_demo::make_edit(shown, skeleton_solver_demo::delete_hole{.loop = loop_index{1}});
    ASSERT_EQ(describe_selection(shown.selected), "vertex 1 3");
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 2 3");
}

void check_undo_and_redo_of_a_reverse_map_the_indices()
{
    session shown = make_session_selecting(make_square_input({}), make_edge(0, 0));
    skeleton_solver_demo::make_edit(shown, skeleton_solver_demo::reverse_loop{.loop = loop_index{0}});
    ASSERT_EQ(describe_selection(shown.selected), "edge 0 2");
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "edge 0 0");
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "edge 0 2");
}

// After the undo of a delete of vertex 1, the old vertex 3 is the one to come down to 2 again.
void check_redo_follows_the_edit_forward()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(shown, make_delete_vertex(1));
    skeleton_solver_demo::undo_edit(shown);
    skeleton_solver_demo::select_element(shown, make_vertex(0, 3));
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
}

// A history whose edits are not held cannot say what an undo moved, so the selection is not kept.
void check_history_without_its_edits_clears_the_selection()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    shown.history.edits.clear();
    skeleton_solver_demo::select_element(shown, make_vertex(0, 2));
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "none");
}
}
