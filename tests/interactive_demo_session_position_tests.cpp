#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::session;
using skeleton_solver_demo::snapshot_index;

void check_opening_is_at_the_result();
void check_each_snapshot_is_a_step();
void check_past_the_last_snapshot_is_the_result();
void check_no_step_is_the_result();
void check_refusal_has_no_step();
void check_edited_input_has_no_graph();
void check_step_is_kept_through_an_edit_and_its_undo();
void check_changed_outcome_keeps_the_step_where_it_exists();

void add_position_rows()
{
    add_test("skeleton.interactive_demo.session.position_opens_at_the_result", check_opening_is_at_the_result);
    add_test("skeleton.interactive_demo.session.position_each_snapshot_is_a_step", check_each_snapshot_is_a_step);
    add_test("skeleton.interactive_demo.session.position_past_the_last_snapshot_is_the_result",
             check_past_the_last_snapshot_is_the_result);
    add_test("skeleton.interactive_demo.session.position_no_step_is_the_result", check_no_step_is_the_result);
    add_test("skeleton.interactive_demo.session.position_a_refusal_has_no_step", check_refusal_has_no_step);
    add_test("skeleton.interactive_demo.session.position_an_edited_input_has_no_graph",
             check_edited_input_has_no_graph);
    add_test("skeleton.interactive_demo.session.position_kept_through_an_edit_and_its_undo",
             check_step_is_kept_through_an_edit_and_its_undo);
    add_test("skeleton.interactive_demo.session.position_kept_where_it_exists_and_lost_where_it_does_not",
             check_changed_outcome_keeps_the_step_where_it_exists);
}

void check_opening_is_at_the_result()
{
    session const shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_each_snapshot_is_a_step()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{0});
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{get_snapshot_mark(0)});
    skeleton_solver_demo::show_step(shown, snapshot_index{1});
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{get_snapshot_mark(1)});
    skeleton_solver_demo::show_step(shown, snapshot_index{2});
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{get_snapshot_mark(2)});
    EXPECT_EQ(shown.step, std::optional<snapshot_index>{snapshot_index{2}});
}

// The record's first failed snapshot is 9 among three, and stepping to it reaches the result and reads nothing beyond.
void check_past_the_last_snapshot_is_the_result()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{2});
    skeleton_solver_demo::show_step(shown, snapshot_index{3});
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
    skeleton_solver_demo::show_step(shown, snapshot_index{9});
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_no_step_is_the_result()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{1});
    skeleton_solver_demo::show_step(shown, std::nullopt);
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_refusal_has_no_step()
{
    session shown = skeleton_solver_demo::make_replay_session(make_too_few_vertices_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{0});
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_FALSE(get_shown_mark(shown).has_value());
}

void check_edited_input_has_no_graph()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::show_step(shown, snapshot_index{1});
    EXPECT_FALSE(get_shown_mark(shown).has_value());
}

void check_step_is_kept_through_an_edit_and_its_undo()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{1});
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_FALSE(get_shown_mark(shown).has_value());
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{get_snapshot_mark(1)});
}

// Demo 33: the same step is shown of an outcome that has it, and the result of one that has not.
void check_changed_outcome_keeps_the_step_where_it_exists()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{2});
    shown.opened = make_solved_record_of(4);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{get_snapshot_mark(2)});
    shown.opened = make_solved_record_of(2);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}
}
