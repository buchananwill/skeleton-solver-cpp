#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::session;

void check_new_history();
void check_edit_appends_a_state();
void check_edit_drops_the_states_after_the_current();
void check_undo_and_redo_move_along_the_history();
void check_edit_that_names_nothing_appends_nothing();
void check_edit_of_unchanged_text_appends_nothing();
void check_default_session_holds_the_empty_input();
void check_history_knows_its_last_state();

void add_history_rows()
{
    add_test("skeleton.interactive_demo.session.history_starts_at_the_input", check_new_history);
    add_test("skeleton.interactive_demo.session.history_appends_an_edit", check_edit_appends_a_state);
    add_test("skeleton.interactive_demo.session.history_drops_the_states_after_the_current",
             check_edit_drops_the_states_after_the_current);
    add_test("skeleton.interactive_demo.session.history_undo_and_redo_stop_at_the_ends",
             check_undo_and_redo_move_along_the_history);
    add_test("skeleton.interactive_demo.session.history_ignores_an_edit_that_names_nothing",
             check_edit_that_names_nothing_appends_nothing);
    add_test("skeleton.interactive_demo.session.history_ignores_an_edit_of_unchanged_text",
             check_edit_of_unchanged_text_appends_nothing);
    add_test("skeleton.interactive_demo.session.history_of_a_default_session_is_the_empty_input",
             check_default_session_holds_the_empty_input);
    add_test("skeleton.interactive_demo.session.history_knows_its_last_state", check_history_knows_its_last_state);
}

void check_new_history()
{
    session const shown = skeleton_solver_demo::make_session(make_square_input({}));
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_FALSE(shown.opened.has_value());
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

void check_history_knows_its_last_state()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    EXPECT_TRUE(shown.history.is_at_last_state());
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_TRUE(shown.history.is_at_last_state());
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_FALSE(shown.history.is_at_last_state());
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_TRUE(shown.history.is_at_last_state());
}

void check_edit_appends_a_state()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    ASSERT_EQ(count_states(shown.history), 2U);
    EXPECT_EQ(count_undoable_edits(shown.history), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(0, {.x = 5, .y = 6})));
    EXPECT_TRUE(have_same_input(get_state(shown.history, 0), make_square_input({})));
}

void check_edit_drops_the_states_after_the_current()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 1, .y = 1}));
    skeleton_solver_demo::make_edit(shown, make_move(1, {.x = 2, .y = 2}));
    skeleton_solver_demo::undo_edit(shown);
    skeleton_solver_demo::make_edit(shown, make_move(2, {.x = 3, .y = 3}));
    ASSERT_EQ(count_states(shown.history), 3U);
    EXPECT_EQ(count_undoable_edits(shown.history), 2U);
    EXPECT_TRUE(have_same_input(get_state(shown.history, 1), make_square_moved(0, {.x = 1, .y = 1})));
    EXPECT_TRUE(have_same_input(
        get_state(shown.history, 2),
        make_loops_input({{.vertices = {{.x = 1, .y = 1}, corner_b, {.x = 3, .y = 3}, corner_d}, .weights = {}}})));
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(count_undoable_edits(shown.history), 2U);
}

void check_undo_and_redo_move_along_the_history()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(count_undoable_edits(shown.history), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_moved(0, {.x = 5, .y = 6})));
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(count_undoable_edits(shown.history), 1U);
    EXPECT_EQ(count_states(shown.history), 2U);
}

void check_edit_that_names_nothing_appends_nothing()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(
        shown, skeleton_solver_demo::move_vertex{
                   .vertex = {.loop = skeleton_solver::loop_index{3}, .vertex = skeleton_solver::input_vertex_index{0}},
                   .position = {.x = 5, .y = 6}});
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
}

// A winding already at its value and a vertex moved to where it is leave the text as it was.
void check_edit_of_unchanged_text_appends_nothing()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::make_edit(
        shown, skeleton_solver_demo::set_winding{.value = skeleton_solver::winding_policy::normalise});
    skeleton_solver_demo::make_edit(shown, make_move(0, corner_a));
    EXPECT_EQ(count_states(shown.history), 1U);
    EXPECT_EQ(count_undoable_edits(shown.history), 0U);
}

// A session nobody made from an input still has a state to show, to edit and to come back to.
void check_default_session_holds_the_empty_input()
{
    session shown{};
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), skeleton_solver_demo::solve_input{}));
    skeleton_solver_demo::undo_edit(shown);
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_EQ(count_states(shown.history), 1U);
    skeleton_solver_demo::make_edit(shown,
                                    skeleton_solver_demo::add_hole{.half_side = skeleton_solver_demo::hole_half_side{1},
                                                                   .centre = {.x = 2, .y = 3}});
    EXPECT_EQ(skeleton_solver_demo::get_input(shown).loops.size(), 1U);
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), skeleton_solver_demo::solve_input{}));
}
}
