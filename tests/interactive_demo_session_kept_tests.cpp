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

namespace skeleton_solver_tests::detail
{
using skeleton_solver::input_edge_index;
using skeleton_solver::input_vertex_index;
using skeleton_solver::loop_index;
using skeleton_solver_demo::loop_edge;
using skeleton_solver_demo::loop_vertex;
using skeleton_solver_demo::make_edit;
using skeleton_solver_demo::select_element;
using skeleton_solver_demo::session;
using skeleton_solver_demo::undo_edit;

[[nodiscard]] session make_square_session_selecting(skeleton_solver_demo::selection chosen);
[[nodiscard]] session make_holed_session_selecting(skeleton_solver_demo::selection chosen);
void check_graph_selection_cleared_by_an_edit();
void check_graph_selection_kept_by_an_edit_that_changes_nothing();
void check_input_selection_kept_while_held();
void check_inserted_vertex_selected();
void check_deleted_vertex_cleared();
void check_other_vertex_kept_by_a_delete();
void check_vertex_beyond_the_shorter_loop_cleared();
void check_deleted_hole_clears_its_selection();
void check_undo_clears_what_the_earlier_input_lacks();
void check_undo_clears_a_graph_selection();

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
    add_test("skeleton.interactive_demo.session.kept_other_vertex_kept_by_a_delete",
             check_other_vertex_kept_by_a_delete);
    add_test("skeleton.interactive_demo.session.kept_vertex_beyond_the_shorter_loop_cleared",
             check_vertex_beyond_the_shorter_loop_cleared);
    add_test("skeleton.interactive_demo.session.kept_deleted_hole_clears_its_selection",
             check_deleted_hole_clears_its_selection);
    add_test("skeleton.interactive_demo.session.kept_undo_clears_what_the_earlier_input_lacks",
             check_undo_clears_what_the_earlier_input_lacks);
    add_test("skeleton.interactive_demo.session.kept_undo_clears_a_graph_selection",
             check_undo_clears_a_graph_selection);
}

session make_square_session_selecting(skeleton_solver_demo::selection chosen)
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    select_element(shown, chosen);
    return shown;
}

// An outline and a hole, which are loops 0 and 1.
session make_holed_session_selecting(skeleton_solver_demo::selection chosen)
{
    session shown = skeleton_solver_demo::make_session(make_loops_input({make_square_loop({}), make_square_loop({})}));
    select_element(shown, chosen);
    return shown;
}

void check_graph_selection_cleared_by_an_edit()
{
    session node = make_square_session_selecting(skeleton_solver::node_id{3});
    make_edit(node, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(node.selected), "none");
    session edge = make_square_session_selecting(skeleton_solver::edge_id{4});
    make_edit(edge, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(edge.selected), "none");
}

// An edit that names nothing and one that leaves the text as it was change no input.
void check_graph_selection_kept_by_an_edit_that_changes_nothing()
{
    session shown = make_square_session_selecting(skeleton_solver::node_id{3});
    make_edit(shown, make_move(9, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(shown.selected), "node 3");
    make_edit(shown, skeleton_solver_demo::set_winding{.value = skeleton_solver::winding_policy::normalise});
    EXPECT_EQ(describe_selection(shown.selected), "node 3");
}

void check_input_selection_kept_while_held()
{
    session shown = make_square_session_selecting(loop_vertex{.loop = loop_index{0}, .vertex = input_vertex_index{2}});
    make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
    select_element(shown, loop_edge{.loop = loop_index{0}, .edge = input_edge_index{1}});
    make_edit(shown, make_move(0, {.x = 7, .y = 8}));
    EXPECT_EQ(describe_selection(shown.selected), "edge 0 1");
    select_element(shown, loop_index{0});
    make_edit(shown, make_move(0, {.x = 9, .y = 10}));
    EXPECT_EQ(describe_selection(shown.selected), "loop 0");
}

// Inserting on edge 1 puts the vertex at index 2, whatever was selected.
void check_inserted_vertex_selected()
{
    session shown = make_square_session_selecting(skeleton_solver::node_id{3});
    make_edit(shown, skeleton_solver_demo::insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{1}},
                                                         .position = {.x = 2, .y = 4}});
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
}

void check_deleted_vertex_cleared()
{
    session shown = make_square_session_selecting(loop_vertex{.loop = loop_index{0}, .vertex = input_vertex_index{1}});
    make_edit(shown,
              skeleton_solver_demo::delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{1}}});
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

void check_other_vertex_kept_by_a_delete()
{
    session shown = make_square_session_selecting(loop_vertex{.loop = loop_index{0}, .vertex = input_vertex_index{0}});
    make_edit(shown,
              skeleton_solver_demo::delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{3}}});
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 0");
}

// The square has four vertices, so after one is deleted index 3 names none.
void check_vertex_beyond_the_shorter_loop_cleared()
{
    session shown = make_square_session_selecting(loop_vertex{.loop = loop_index{0}, .vertex = input_vertex_index{3}});
    make_edit(shown,
              skeleton_solver_demo::delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{1}}});
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

void check_deleted_hole_clears_its_selection()
{
    session hole_edge = make_holed_session_selecting(loop_edge{.loop = loop_index{1}, .edge = input_edge_index{2}});
    make_edit(hole_edge, skeleton_solver_demo::delete_hole{.loop = loop_index{1}});
    EXPECT_EQ(describe_selection(hole_edge.selected), "none");
    session hole_loop = make_holed_session_selecting(loop_index{1});
    make_edit(hole_loop, skeleton_solver_demo::delete_hole{.loop = loop_index{1}});
    EXPECT_EQ(describe_selection(hole_loop.selected), "none");
    session outline = make_holed_session_selecting(loop_index{0});
    make_edit(outline, skeleton_solver_demo::delete_hole{.loop = loop_index{1}});
    EXPECT_EQ(describe_selection(outline.selected), "loop 0");
}

// A hole added and selected is gone from the input that undo returns to.
void check_undo_clears_what_the_earlier_input_lacks()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    make_edit(shown, skeleton_solver_demo::add_hole{.half_side = skeleton_solver_demo::hole_half_side{1},
                                                    .centre = {.x = 2, .y = 2}});
    select_element(shown, loop_vertex{.loop = loop_index{1}, .vertex = input_vertex_index{0}});
    undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "none");
    select_element(shown, loop_vertex{.loop = loop_index{0}, .vertex = input_vertex_index{0}});
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 0");
}

void check_undo_clears_a_graph_selection()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    select_element(shown, skeleton_solver::edge_id{4});
    undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "none");
}
}
