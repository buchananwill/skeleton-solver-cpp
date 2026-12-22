#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::make_edit;
using skeleton_solver_demo::make_replay_session;
using skeleton_solver_demo::make_session;
using skeleton_solver_demo::select_element;
using skeleton_solver_demo::session;
using skeleton_solver_demo::show_origin;
using skeleton_solver_demo::show_step;
using skeleton_solver_demo::shown_origin;
using skeleton_solver_demo::snapshot_index;
using skeleton_solver_demo::undo_edit;

void check_opening_is_at_the_result();
void check_each_snapshot_is_a_step();
void check_past_the_last_snapshot_is_the_result();
void check_no_step_is_the_result();
void check_refusal_has_no_step();
void check_edited_input_has_no_graph();
void check_step_is_kept_through_an_edit_and_its_undo();
void check_changed_outcome_keeps_the_step_where_it_exists();
void check_recorded_origin_refused_for_an_edited_case();
void check_recorded_origin_refused_without_an_opened_case();
void check_origin_switch_keeps_step_and_selection();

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

void add_origin_rows()
{
    add_test("skeleton.interactive_demo.session.origin_recorded_refused_for_an_edited_case",
             check_recorded_origin_refused_for_an_edited_case);
    add_test("skeleton.interactive_demo.session.origin_recorded_refused_without_an_opened_case",
             check_recorded_origin_refused_without_an_opened_case);
    add_test("skeleton.interactive_demo.session.origin_switch_keeps_the_step_and_the_selection",
             check_origin_switch_keeps_step_and_selection);
}

void check_opening_is_at_the_result()
{
    session const shown = make_replay_session(make_solved_record());
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_each_snapshot_is_a_step()
{
    session shown = make_replay_session(make_solved_record());
    show_step(shown, snapshot_index{0});
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{10});
    show_step(shown, snapshot_index{1});
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{11});
    show_step(shown, snapshot_index{2});
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{12});
    EXPECT_EQ(shown.step.value_or(snapshot_index{99}).value, 2U);
}

// The record's first failed snapshot is 9 among three, and stepping to it reaches the result and reads nothing beyond.
void check_past_the_last_snapshot_is_the_result()
{
    session shown = make_replay_session(make_solved_record());
    show_step(shown, snapshot_index{2});
    show_step(shown, snapshot_index{3});
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
    show_step(shown, snapshot_index{9});
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_no_step_is_the_result()
{
    session shown = make_replay_session(make_solved_record());
    show_step(shown, snapshot_index{1});
    show_step(shown, std::nullopt);
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_refusal_has_no_step()
{
    session shown = make_replay_session(make_refused_record({.kind = skeleton_solver::refusal_kind::too_few_vertices,
                                                             .loop = skeleton_solver::loop_index{0},
                                                             .index = std::nullopt,
                                                             .detail = "refused"}));
    show_step(shown, snapshot_index{0});
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_FALSE(get_shown_mark(shown).has_value());
}

void check_edited_input_has_no_graph()
{
    session shown = make_session(make_square_input({}));
    show_step(shown, snapshot_index{1});
    EXPECT_FALSE(get_shown_mark(shown).has_value());
}

void check_step_is_kept_through_an_edit_and_its_undo()
{
    session shown = make_replay_session(make_solved_record());
    show_step(shown, snapshot_index{1});
    make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_FALSE(get_shown_mark(shown).has_value());
    undo_edit(shown);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{11});
}

// Demo 33: the same step is shown of an outcome that has it, and the result of one that has not.
void check_changed_outcome_keeps_the_step_where_it_exists()
{
    session shown = make_replay_session(make_solved_record());
    show_step(shown, snapshot_index{2});
    shown.opened = make_solved_record_of(4);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{12});
    shown.opened = make_solved_record_of(2);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
    shown.opened = make_solved_record_of(5);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{12});
}

void check_recorded_origin_refused_for_an_edited_case()
{
    session shown = make_replay_session(make_solved_record());
    show_origin(shown, shown_origin::solved);
    EXPECT_EQ(shown.origin, shown_origin::solved);
    EXPECT_FALSE(get_shown_mark(shown).has_value());
    make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(shown.origin, shown_origin::solved);
    undo_edit(shown);
    show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(shown.origin, shown_origin::recorded);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_recorded_origin_refused_without_an_opened_case()
{
    session shown = make_session(make_square_input({}));
    show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(shown.origin, shown_origin::solved);
}

void check_origin_switch_keeps_step_and_selection()
{
    session shown = make_replay_session(make_solved_record());
    show_step(shown, snapshot_index{1});
    select_element(shown, skeleton_solver::node_id{7});
    show_origin(shown, shown_origin::solved);
    EXPECT_EQ(shown.step.value_or(snapshot_index{99}).value, 1U);
    EXPECT_EQ(describe_selection(shown.selected), "node 7");
    show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{11});
    EXPECT_EQ(describe_selection(shown.selected), "node 7");
}
}
