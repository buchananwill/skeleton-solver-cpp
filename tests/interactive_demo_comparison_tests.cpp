#include "corpus_path.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"
#include "source_failure_message.h"
#include "test_registry.h"

#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::session;

[[nodiscard]] skeleton_solver::stepped_solve_outcome make_one_bit_off();
void arrive(session& shown, std::uint64_t generation, skeleton_solver::stepped_solve_outcome outcome);
[[nodiscard]] bool is_reporting_a_difference(session const& shown);
void check_equal_outcome_shows_no_difference();
void check_one_changed_bit_shows_a_line();
void check_edit_clears_the_differences();
void check_edited_case_compares_nothing();
void check_earlier_outcome_compares_nothing();
void check_plain_session_compares_nothing();
void check_corpus_case_solves_without_a_difference();

void add_comparison_rows()
{
    add_test("skeleton.interactive_demo.comparison.an_equal_outcome_shows_none",
             check_equal_outcome_shows_no_difference);
    add_test("skeleton.interactive_demo.comparison.one_changed_bit_shows_a_line", check_one_changed_bit_shows_a_line);
    add_test("skeleton.interactive_demo.comparison.an_edit_clears_them", check_edit_clears_the_differences);
    add_test("skeleton.interactive_demo.comparison.an_edited_case_compares_nothing_until_undone",
             check_edited_case_compares_nothing);
    add_test("skeleton.interactive_demo.comparison.an_earlier_outcome_compares_nothing",
             check_earlier_outcome_compares_nothing);
    add_test("skeleton.interactive_demo.comparison.a_plain_session_compares_nothing",
             check_plain_session_compares_nothing);
    add_test("skeleton.interactive_demo.comparison.a_corpus_case_solves_without_a_difference",
             check_corpus_case_solves_without_a_difference);
}

// The solved record's outcome with the least change of one number.
skeleton_solver::stepped_solve_outcome make_one_bit_off()
{
    skeleton_solver::stepped_solve_outcome outcome = make_solved_record().outcome;
    std::get<skeleton_solver::stepped_solve_result>(outcome).result.normalisation.to_unit_scale =
        skeleton_solver::to_unit_factor{std::nextafter(0.0, 1.0)};
    return outcome;
}

void arrive(session& shown, std::uint64_t generation, skeleton_solver::stepped_solve_outcome outcome)
{
    skeleton_solver_demo::take_solved_outcome(
        shown, {.generation = skeleton_solver_demo::solve_generation{generation}, .outcome = std::move(outcome)});
}

bool is_reporting_a_difference(session const& shown)
{
    std::vector<skeleton_solver_demo::report_line> const lines =
        skeleton_solver_demo::compose_report(shown, skeleton_solver_oracle::case_roster::none);
    return std::ranges::any_of(lines, [](skeleton_solver_demo::report_line const& line) {
        return line.text.starts_with("differs from record: normalisation to_unit_scale");
    });
}

void check_equal_outcome_shows_no_difference()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{1}});
    arrive(shown, 1, make_solved_record().outcome);
    EXPECT_FALSE(skeleton_solver_demo::is_solving(shown));
    EXPECT_EQ(shown.differences, std::vector<std::string>{});
    EXPECT_FALSE(is_reporting_a_difference(shown));
}

void check_one_changed_bit_shows_a_line()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{1}});
    arrive(shown, 1, make_one_bit_off());
    EXPECT_EQ(shown.differences.size(), 1U);
    EXPECT_TRUE(is_reporting_a_difference(shown));
}

void check_edit_clears_the_differences()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{1}});
    arrive(shown, 1, make_one_bit_off());
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -1, .y = 0}));
    EXPECT_EQ(shown.differences, std::vector<std::string>{});
    EXPECT_FALSE(is_reporting_a_difference(shown));
}

void check_edited_case_compares_nothing()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -1, .y = 0}));
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{1}});
    arrive(shown, 1, make_one_bit_off());
    EXPECT_EQ(shown.differences, std::vector<std::string>{});
    skeleton_solver_demo::undo_edit(shown);
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{2}});
    arrive(shown, 2, make_one_bit_off());
    EXPECT_EQ(shown.differences.size(), 1U);
}

void check_earlier_outcome_compares_nothing()
{
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{1}});
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{2}});
    arrive(shown, 1, make_one_bit_off());
    EXPECT_EQ(shown.differences, std::vector<std::string>{});
}

void check_plain_session_compares_nothing()
{
    session shown = skeleton_solver_demo::make_session(
        skeleton_solver_demo::get_input(skeleton_solver_demo::make_replay_session(make_solved_record())));
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{std::uint64_t{1}});
    arrive(shown, 1, make_one_bit_off());
    EXPECT_EQ(shown.differences, std::vector<std::string>{});
}

void check_corpus_case_solves_without_a_difference()
{
    std::optional<session> opened =
        expect_read(skeleton_solver_demo::open_session(make_corpus_path("cases/single/triangle.case")));
    if (!opened)
    {
        return;
    }
    skeleton_solver_demo::solve_worker worker = skeleton_solver_demo::start_solve_worker();
    await_current_outcome(*opened, worker);
    ASSERT_TRUE(skeleton_solver_demo::get_shown_outcome(*opened).has_value());
    EXPECT_EQ(opened->differences, std::vector<std::string>{});
}
}
