#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <limits>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::cancel_preview;
using skeleton_solver_demo::commit_preview;
using skeleton_solver_demo::make_edit;
using skeleton_solver_demo::make_session;
using skeleton_solver_demo::preview_edit;
using skeleton_solver_demo::select_element;
using skeleton_solver_demo::session;
using skeleton_solver_demo::undo_edit;

void check_preview_shows_without_committing();
void check_movement_replaces_the_preview_from_the_committed_state();
void check_commit_appends_one_state();
void check_cancel_restores_by_bits();
void check_commit_of_unchanged_text_appends_nothing();
void check_no_preview_to_commit_or_cancel();
void check_preview_that_names_nothing_changes_nothing();
void check_edit_replaces_a_preview();
void check_undo_drops_a_preview();
void check_preview_selection();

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
    add_test("skeleton.interactive_demo.session.preview_dropped_by_undo", check_undo_drops_a_preview);
    add_test("skeleton.interactive_demo.session.preview_selection", check_preview_selection);
}

void check_preview_shows_without_committing()
{
    session shown = make_session(make_square_input({}));
    preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_TRUE(shown.preview.has_value());
    EXPECT_TRUE(have_same_input(get_input(shown), make_square_moved(0, {.x = 5, .y = 6})));
    EXPECT_EQ(shown.history.states.size(), 1U);
    EXPECT_TRUE(have_same_input(shown.history.states[0], make_square_input({})));
}

// Each movement is the edit applied to the committed square, so vertex 0 does not stay where the first one put it.
void check_movement_replaces_the_preview_from_the_committed_state()
{
    session shown = make_session(make_square_input({}));
    preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    preview_edit(shown, make_move(1, {.x = 7, .y = 8}));
    EXPECT_TRUE(have_same_input(get_input(shown), make_square_moved(1, {.x = 7, .y = 8})));
}

void check_commit_appends_one_state()
{
    session shown = make_session(make_square_input({}));
    preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    preview_edit(shown, make_move(0, {.x = 7, .y = 8}));
    commit_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    ASSERT_EQ(shown.history.states.size(), 2U);
    EXPECT_EQ(shown.history.current, 1U);
    EXPECT_TRUE(have_same_input(get_input(shown), make_square_moved(0, {.x = 7, .y = 8})));
}

// The start has a negative zero and a NaN, which only a comparison of bits keeps apart from other numbers.
void check_cancel_restores_by_bits()
{
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    skeleton_solver_demo::solve_input const start = make_loops_input(
        {{.vertices = {{.x = -0.0, .y = 0}, corner_b, {.x = not_a_number, .y = 4}, corner_d}, .weights = {}}});
    session shown = make_session(start);
    preview_edit(shown, make_move(1, {.x = 5, .y = 6}));
    cancel_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(shown.history.states.size(), 1U);
    EXPECT_TRUE(have_same_input(get_input(shown), start));
}

void check_commit_of_unchanged_text_appends_nothing()
{
    session shown = make_session(make_square_input({}));
    preview_edit(shown, make_move(0, corner_a));
    commit_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(shown.history.states.size(), 1U);
}

void check_no_preview_to_commit_or_cancel()
{
    session shown = make_session(make_square_input({}));
    commit_preview(shown);
    cancel_preview(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(shown.history.states.size(), 1U);
    EXPECT_TRUE(have_same_input(get_input(shown), make_square_input({})));
}

void check_preview_that_names_nothing_changes_nothing()
{
    session shown = make_session(make_square_input({}));
    preview_edit(shown, make_move(9, {.x = 5, .y = 6}));
    EXPECT_FALSE(shown.preview.has_value());
    preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    preview_edit(shown, make_move(9, {.x = 7, .y = 8}));
    EXPECT_TRUE(have_same_input(get_input(shown), make_square_moved(0, {.x = 5, .y = 6})));
}

// An edit is made on the committed state, so a drag in progress is dropped by it.
void check_edit_replaces_a_preview()
{
    session shown = make_session(make_square_input({}));
    preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    make_edit(shown, make_move(1, {.x = 7, .y = 8}));
    EXPECT_FALSE(shown.preview.has_value());
    ASSERT_EQ(shown.history.states.size(), 2U);
    EXPECT_TRUE(have_same_input(get_input(shown), make_square_moved(1, {.x = 7, .y = 8})));
}

void check_undo_drops_a_preview()
{
    session shown = make_session(make_square_input({}));
    make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    preview_edit(shown, make_move(1, {.x = 7, .y = 8}));
    undo_edit(shown);
    EXPECT_FALSE(shown.preview.has_value());
    EXPECT_EQ(shown.history.current, 0U);
    EXPECT_TRUE(have_same_input(get_input(shown), make_square_input({})));
}

// A graph selection gives way to the first movement, and a vertex of the input stays selected through it and a cancel.
void check_preview_selection()
{
    session shown = make_session(make_square_input({}));
    select_element(shown, skeleton_solver::node_id{3});
    preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(describe_selection(shown.selected), "none");
    select_element(shown, skeleton_solver_demo::loop_vertex{.loop = skeleton_solver::loop_index{0},
                                                            .vertex = skeleton_solver::input_vertex_index{0}});
    preview_edit(shown, make_move(0, {.x = 7, .y = 8}));
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 0");
    cancel_preview(shown);
    EXPECT_EQ(describe_selection(shown.selected), "vertex 0 0");
}
}
