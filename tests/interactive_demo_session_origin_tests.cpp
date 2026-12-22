#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::session;
using skeleton_solver_demo::shown_origin;
using skeleton_solver_demo::snapshot_index;

void check_recorded_origin_refused_for_an_edited_case();
void check_recorded_origin_refused_without_an_opened_case();
void check_origin_switch_keeps_step_and_selection();
void check_shown_origin_is_derived_from_the_state();

void add_origin_rows()
{
    add_test("skeleton.interactive_demo.session.origin_recorded_refused_for_an_edited_case",
             check_recorded_origin_refused_for_an_edited_case);
    add_test("skeleton.interactive_demo.session.origin_recorded_refused_without_an_opened_case",
             check_recorded_origin_refused_without_an_opened_case);
    add_test("skeleton.interactive_demo.session.origin_switch_keeps_the_step_and_the_selection",
             check_origin_switch_keeps_step_and_selection);
    add_test("skeleton.interactive_demo.session.origin_shown_is_derived_from_the_state",
             check_shown_origin_is_derived_from_the_state);
}

void check_recorded_origin_refused_for_an_edited_case()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::show_origin(shown, shown_origin::solved);
    EXPECT_EQ(shown.origin, shown_origin::solved);
    EXPECT_FALSE(get_shown_mark(shown).has_value());
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    skeleton_solver_demo::show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(shown.origin, shown_origin::solved);
    skeleton_solver_demo::undo_edit(shown);
    skeleton_solver_demo::show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(shown.origin, shown_origin::recorded);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_recorded_origin_refused_without_an_opened_case()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(shown.origin, shown_origin::solved);
}

void check_origin_switch_keeps_step_and_selection()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{1});
    skeleton_solver_demo::select_element(shown, skeleton_solver::node_id{7});
    skeleton_solver_demo::show_origin(shown, shown_origin::solved);
    EXPECT_EQ(shown.step, std::optional<snapshot_index>{snapshot_index{1}});
    EXPECT_EQ(describe_selection(shown.selected), "node 7");
    skeleton_solver_demo::show_origin(shown, shown_origin::recorded);
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{get_snapshot_mark(1)});
    EXPECT_EQ(describe_selection(shown.selected), "node 7");
}

// An edit leaves the person's choice as it was and shows solved, and undoing to the first state shows the choice again.
void check_shown_origin_is_derived_from_the_state()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    EXPECT_EQ(skeleton_solver_demo::get_shown_origin(shown), shown_origin::recorded);
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_EQ(shown.origin, shown_origin::recorded);
    EXPECT_EQ(skeleton_solver_demo::get_shown_origin(shown), shown_origin::solved);
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_EQ(skeleton_solver_demo::get_shown_origin(shown), shown_origin::recorded);
    skeleton_solver_demo::show_origin(shown, shown_origin::solved);
    EXPECT_EQ(skeleton_solver_demo::get_shown_origin(shown), shown_origin::solved);
    session plain = skeleton_solver_demo::make_session(make_square_input({}));
    plain.origin = shown_origin::recorded;
    EXPECT_EQ(skeleton_solver_demo::get_shown_origin(plain), shown_origin::solved);
}
}
