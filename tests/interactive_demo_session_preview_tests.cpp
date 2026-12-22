#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <limits>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::input_edge_index;
using skeleton_solver::input_vertex_index;
using skeleton_solver::loop_index;
using skeleton_solver_demo::loop_vertex;
using skeleton_solver_demo::session;

[[nodiscard]] skeleton_solver_demo::edit make_insert_on_first_edge();
[[nodiscard]] skeleton_solver_demo::selection make_outline_vertex(int vertex);
void check_preview_shows_without_committing();
void check_movement_replaces_the_preview_from_the_committed_state();
void check_commit_appends_one_state();
void check_cancel_restores_by_bits();
void check_commit_of_unchanged_text_appends_nothing();
void check_no_preview_to_commit_or_cancel();
void check_preview_that_names_nothing_changes_nothing();
void check_edit_replaces_a_preview();
void check_edit_that_names_nothing_keeps_a_preview();
void check_edit_of_unchanged_text_drops_a_preview();
void check_undo_drops_a_preview();
void check_undo_at_the_first_state_drops_a_preview();
void check_redo_at_the_last_state_drops_a_preview();
void check_preview_selection();
void check_cancel_of_a_previewed_insert_clears_the_inserted_vertex();
void check_commit_of_a_previewed_insert_keeps_the_inserted_vertex();
void check_next_movement_follows_the_committed_input();

void add_preview_rows()
{
    add_test("skeleton.interactive_demo.session.preview_shows_without_committing",
             check_preview_shows_without_committing);
    add_test("skeleton.interactive_demo.session.preview_movement_replaces_it_from_the_committed_state",
             check_movement_replaces_the_preview_from_the_committed_state);
    add_test("skeleton.interactive_demo.session.preview_commit_appends_one_state", check_commit_appends_one_state);
    add_test("skeleton.interactive_demo.session.preview_cancel_restores_by_bits", check_cancel_restores_by_bits);
    add_test("skeleton.interactive_demo.session.preview_commit_of_unchanged_text_appends_nothing",
             check_commit_of_unchanged_text_appends_nothing);
    add_test("skeleton.interactive_demo.session.preview_commit_and_cancel_without_one_change_nothing",
             check_no_preview_to_commit_or_cancel);
    add_test("skeleton.interactive_demo.session.preview_that_names_nothing_changes_nothing",
             check_preview_that_names_nothing_changes_nothing);
    add_test("skeleton.interactive_demo.session.preview_replaced_by_an_edit", check_edit_replaces_a_preview);
    add_test("skeleton.interactive_demo.session.preview_kept_by_an_edit_that_names_nothing",
             check_edit_that_names_nothing_keeps_a_preview);
    add_test("skeleton.interactive_demo.session.preview_dropped_by_an_edit_of_unchanged_text",
             check_edit_of_unchanged_text_drops_a_preview);
    add_test("skeleton.interactive_demo.session.preview_dropped_by_undo", check_undo_drops_a_preview);
    add_test("skeleton.interactive_demo.session.preview_dropped_by_undo_at_the_first_state",
             check_undo_at_the_first_state_drops_a_preview);
    add_test("skeleton.interactive_demo.session.preview_dropped_by_redo_at_the_last_state",
             check_redo_at_the_last_state_drops_a_preview);
    add_test("skeleton.interactive_demo.session.preview_selection", check_preview_selection);
    add_test("skeleton.interactive_demo.session.preview_cancel_of_an_insert_clears_the_inserted_vertex",
             check_cancel_of_a_previewed_insert_clears_the_inserted_vertex);
    add_test("skeleton.interactive_demo.session.preview_commit_of_an_insert_keeps_the_inserted_vertex",
             check_commit_of_a_previewed_insert_keeps_the_inserted_vertex);
    add_test("skeleton.interactive_demo.session.preview_next_movement_follows_the_committed_input",
             check_next_movement_follows_the_committed_input);
}

skeleton_solver_demo::edit make_insert_on_first_edge()
{
    return skeleton_solver_demo::insert_vertex{.edge = {.loop = loop_index{0}, .edge = input_edge_index{1}},
                                               .position = {.x = 2, .y = 4}};
}

skeleton_solver_demo::selection make_outline_vertex(int vertex)
{
    return loop_vertex{.loop = loop_index{0}, .vertex = input_vertex_index{vertex}};
}

void check_preview_shows_without_committing()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_TRUE(shown.preview.has_value());
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(0, {.x = 5, .y = 6})));
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_TRUE(have_same_input(get_state(shown.history, 0), make_square_input({})));
}

// Each movement is the edit applied to the committed square, so vertex 0 does not stay where the first one put it.
void check_movement_replaces_the_preview_from_the_committed_state()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::preview_edit(shown, make_move(1, {.x = 7, .y = 8}));
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(1, {.x = 7, .y = 8})));
}

void check_commit_appends_one_state()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 7, .y = 8}));
    skeleton_solver_demo::commit_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_FALSE(shown.previewed.has_value());
    ASSERT_EQ(count_states(shown.history), 2U);
    EXPECT_EQ(count_undoable_edits(shown.history), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(0, {.x = 7, .y = 8})));
}

// The start has a negative zero and a NaN, which only a comparison of bits keeps apart from other numbers.
void check_cancel_restores_by_bits()
{
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    skeleton_solver_demo::solve_input const start = make_loops_input(
        {{.vertices = {{.x = -0.0, .y = 0}, corner_b, {.x = not_a_number, .y = 4}, corner_d}, .weights = {}}});
    session shown = skeleton_solver_demo::make_session(start);
    skeleton_solver_demo::preview_edit(shown, make_move(1, {.x = 5, .y = 6}));
    skeleton_solver_demo::cancel_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_FALSE(shown.previewed.has_value());
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), start));
}

void check_commit_of_unchanged_text_appends_nothing()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, corner_a));
    skeleton_solver_demo::commit_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(count_states(shown.history), 1U);
}

void check_no_preview_to_commit_or_cancel()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::commit_preview(shown);
    skeleton_solver_demo::cancel_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
}

void check_preview_that_names_nothing_changes_nothing()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(9, {.x = 5, .y = 6}));
    EXPECT_FALSE(shown.preview.has_value());
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::preview_edit(shown, make_move(9, {.x = 7, .y = 8}));
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(0, {.x = 5, .y = 6})));
}

// An edit is made on the committed state, so a drag in progress is dropped by it.
void check_edit_replaces_a_preview()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::make_edit(shown, make_move(1, {.x = 7, .y = 8}));
    EXPECT_FALSE(shown.preview.has_value());
    ASSERT_EQ(count_states(shown.history), 2U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(1, {.x = 7, .y = 8})));
}

// An edit the session refuses is not an operation it accepts, so the drag goes on.
void check_edit_that_names_nothing_keeps_a_preview()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::make_edit(shown, make_move(9, {.x = 7, .y = 8}));
    EXPECT_TRUE(shown.preview.has_value());
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(0, {.x = 5, .y = 6})));
}

// An edit it accepts that changes nothing still ends the drag, and the committed state stays as it was.
void check_edit_of_unchanged_text_drops_a_preview()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::make_edit(
        shown, skeleton_solver_demo::set_winding{.value = skeleton_solver::winding_policy::normalise});
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
}

void check_undo_drops_a_preview()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::preview_edit(shown, make_move(1, {.x = 7, .y = 8}));
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
}

// Undo with nowhere to go is still an operation the session accepts.
void check_undo_at_the_first_state_drops_a_preview()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(1, {.x = 7, .y = 8}));
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
}

void check_redo_at_the_last_state_drops_a_preview()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_move(1, {.x = 7, .y = 8}));
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
}

// A graph selection gives way to the first movement, and a vertex of the input stays selected through it and a cancel.
void check_preview_selection()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::select_element(shown, skeleton_solver::node_id{3});
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(shown.selected), "none");
    skeleton_solver_demo::select_element(shown, make_outline_vertex(0));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 7, .y = 8}));
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 0");
    skeleton_solver_demo::cancel_preview(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 0");
}

// The inserted vertex is not in the committed input, so the cancel leaves it nothing to name.
void check_cancel_of_a_previewed_insert_clears_the_inserted_vertex()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::select_element(shown, make_outline_vertex(3));
    skeleton_solver_demo::preview_edit(shown, make_insert_on_first_edge());
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
    skeleton_solver_demo::cancel_preview(shown);
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

void check_commit_of_a_previewed_insert_keeps_the_inserted_vertex()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::preview_edit(shown, make_insert_on_first_edge());
    skeleton_solver_demo::commit_preview(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

// Vertex 3 comes down to 2 under a previewed delete and is back at 3 once the next movement replaces it.
void check_next_movement_follows_the_committed_input()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::select_element(shown, make_outline_vertex(3));
    skeleton_solver_demo::preview_edit(
        shown, skeleton_solver_demo::delete_vertex{.vertex = {.loop = loop_index{0}, .vertex = input_vertex_index{1}}});
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 2");
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 3");
}
}
