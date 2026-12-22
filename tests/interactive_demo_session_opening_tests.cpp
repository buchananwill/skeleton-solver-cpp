#include "corpus_path.h"
#include "demo_case_fixtures.h"
#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "planted_text.h"
#include "scratch_directory.h"
#include "solve_input_bits.h"
#include "source_failure_message.h"
#include "test_registry.h"
#include "unread_case_checks.h"

#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/text_file.h>
#include <string>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::session;
using skeleton_solver_demo::shown_origin;

void check_replay_session();
void check_plain_session_shows_nothing();
void check_edited_case_shows_nothing_until_undone();
void check_preview_hides_the_record_until_cancelled();
void check_edit_that_appends_nothing_keeps_the_record();
void check_recorded_file_opens_as_a_replay();
void check_input_file_opens_as_an_input();
void check_reader_fault_is_shown();
void check_unreadable_files();
void check_stray_current_is_the_unedited_state();

void add_opening_rows()
{
    add_test("skeleton.interactive_demo.session.opening_a_record_shows_it_as_recorded", check_replay_session);
    add_test("skeleton.interactive_demo.session.opening_an_input_shows_no_outcome", check_plain_session_shows_nothing);
    add_test("skeleton.interactive_demo.session.opening_an_edited_case_shows_no_outcome_until_undone",
             check_edited_case_shows_nothing_until_undone);
    add_test("skeleton.interactive_demo.session.opening_a_preview_hides_the_record_until_cancelled",
             check_preview_hides_the_record_until_cancelled);
    add_test("skeleton.interactive_demo.session.opening_an_edit_of_unchanged_text_keeps_the_record",
             check_edit_that_appends_nothing_keeps_the_record);
    add_test("skeleton.interactive_demo.session.opening_a_recorded_file_replays_it",
             check_recorded_file_opens_as_a_replay);
    add_test("skeleton.interactive_demo.session.opening_an_input_file_gives_an_input",
             check_input_file_opens_as_an_input);
    add_test("skeleton.interactive_demo.session.opening_shows_a_reader_fault", check_reader_fault_is_shown);
    add_test("skeleton.interactive_demo.session.opening_shows_an_unread_file", check_unreadable_files);
    add_test("skeleton.interactive_demo.session.opening_a_stray_current_at_the_only_state_shows_the_record",
             check_stray_current_is_the_unedited_state);
}

void check_replay_session()
{
    session const shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    EXPECT_TRUE(shown.opened.has_value());
    EXPECT_EQ(shown.origin, shown_origin::recorded);
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(describe_selection(shown.selected), "none");
    EXPECT_EQ(shown.history.states.size(), 1U);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(shown), make_square_input({})));
    EXPECT_EQ(find_result_snapshot_count(shown), std::optional<std::size_t>{3});
}

void check_plain_session_shows_nothing()
{
    session const shown = skeleton_solver_demo::make_session(make_square_input({}));
    EXPECT_EQ(shown.origin, shown_origin::solved);
    EXPECT_FALSE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
    EXPECT_FALSE(get_shown_mark(shown).has_value());
}

// Demo 11: the record is shown exactly while the history stands at its first state.
void check_edited_case_shows_nothing_until_undone()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_FALSE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_TRUE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
    skeleton_solver_demo::redo_edit(shown);
    EXPECT_FALSE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
}

void check_preview_hides_the_record_until_cancelled()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 5, .y = 6}));
    EXPECT_FALSE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
    skeleton_solver_demo::cancel_preview(shown);
    EXPECT_TRUE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
}

void check_edit_that_appends_nothing_keeps_the_record()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::make_edit(
        shown, skeleton_solver_demo::set_winding{.value = skeleton_solver::winding_policy::normalise});
    EXPECT_EQ(shown.history.states.size(), 1U);
    EXPECT_TRUE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
}

void check_recorded_file_opens_as_a_replay()
{
    std::optional<session> const opened =
        expect_read(skeleton_solver_demo::open_session(make_corpus_path("cases/single/triangle.case")));
    if (!opened)
    {
        return;
    }
    ASSERT_TRUE(opened->opened.has_value());
    EXPECT_EQ(opened->origin, shown_origin::recorded);
    EXPECT_EQ(skeleton_solver_demo::get_input(*opened).loops.size(), 1U);
    EXPECT_EQ(skeleton_solver_demo::get_input(*opened).loops[0].vertices.size(), 3U);
    EXPECT_EQ(find_result_snapshot_count(*opened), std::optional<std::size_t>{2});
}

void check_input_file_opens_as_an_input()
{
    scratch_directory const scratch{"session_input"};
    ASSERT_FALSE(scratch.path.empty());
    std::string const path = (scratch.path / "given.case").string();
    ASSERT_FALSE(skeleton_solver_demo::write_solve_input(path, make_given_input()).has_value());
    std::optional<session> const opened = expect_read(skeleton_solver_demo::open_session(path));
    if (!opened)
    {
        return;
    }
    EXPECT_FALSE(opened->opened.has_value());
    EXPECT_EQ(opened->origin, shown_origin::solved);
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::get_input(*opened), make_given_input()));
    EXPECT_FALSE(skeleton_solver_demo::get_shown_outcome(*opened).has_value());
}

// The input records read and the outcome after them does not, so the file is a record that the reader refuses.
void check_reader_fault_is_shown()
{
    scratch_directory const scratch{"session_fault"};
    ASSERT_FALSE(scratch.path.empty());
    std::string const path = (scratch.path / "record.case").string();
    std::optional<std::string> const text =
        replace_lines(skeleton_solver_demo::format_solve_input(make_base_input()), replaced_lines{"end"},
                      replacing_text{"outcome solved\ncomplete 1\nend"});
    ASSERT_TRUE(text.has_value());
    ASSERT_TRUE(skeleton_solver_demo::did_write_text(skeleton_solver_demo::file_path{path}, *text));
    std::string const message = get_failure_message(skeleton_solver_demo::open_session(path));
    EXPECT_TRUE(message.starts_with(path + ":")) << message;
}

// The record is shown where the history stands at its first state, and a current past the end of a history of one
// stands there.
void check_stray_current_is_the_unedited_state()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    shown.history.current = 4;
    EXPECT_EQ(skeleton_solver_demo::get_shown_origin(shown), shown_origin::recorded);
    EXPECT_TRUE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
}

void check_unreadable_files()
{
    check_unread_path(skeleton_solver_demo::open_session);
    check_other_format(skeleton_solver_demo::open_session);
}
}
