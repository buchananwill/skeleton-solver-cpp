#include "corpus_read.h"
#include "oracle_reader_outcome_rows.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
[[nodiscard]] std::optional<skeleton_solver_oracle::case_record> make_expected_with_diagnostic();
[[nodiscard]] skeleton_solver_oracle::case_record make_refused_record();
[[nodiscard]] double make_other_nan();
void check_changed_result(changed_result_row const& row);
template <typename Outcome>
void check_changed(changed_row<Outcome> const& row, skeleton_solver_oracle::case_record const& expected);
void check_equal_solved();
void check_equal_refused();
void check_ignored_details();
void check_nans();
void check_outcome_kinds();
void check_recorded_values();
}

void add_oracle_reader_outcome_tests()
{
    for (auto const& row : detail::make_changed_rows())
    {
        add_test("skeleton.oracle_reader.outcome.changed_" + row.name, [row] { detail::check_changed_result(row); });
    }
    for (auto const& row : detail::make_changed_refusal_rows())
    {
        add_test("skeleton.oracle_reader.outcome.refusal_" + row.name,
                 [row] { detail::check_changed(row, detail::make_refused_record()); });
    }
    add_test("skeleton.oracle_reader.outcome.equal_solved", detail::check_equal_solved);
    add_test("skeleton.oracle_reader.outcome.equal_refused", detail::check_equal_refused);
    add_test("skeleton.oracle_reader.outcome.details_are_ignored", detail::check_ignored_details);
    add_test("skeleton.oracle_reader.outcome.nans_are_equal_by_being_nan", detail::check_nans);
    add_test("skeleton.oracle_reader.outcome.solved_against_refused", detail::check_outcome_kinds);
    add_test("skeleton.oracle_reader.outcome.recorded_values_are_read_as_settled", detail::check_recorded_values);
}

namespace detail
{
// The triangle's record with one causality diagnostic added, so that each field of one can be changed.
std::optional<skeleton_solver_oracle::case_record> make_expected_with_diagnostic()
{
    std::optional<skeleton_solver_oracle::case_record> record =
        read_parsed("cases/single/triangle.case", skeleton_solver_oracle::read_case);
    if (record && std::holds_alternative<skeleton_solver::stepped_solve_result>(record->outcome))
    {
        std::get<skeleton_solver::stepped_solve_result>(record->outcome).result.diagnostics.push_back(make_causality());
    }
    return record;
}

skeleton_solver_oracle::case_record make_refused_record()
{
    return skeleton_solver_oracle::case_record{
        .input = {},
        .outcome = skeleton_solver::input_refusal{.kind = skeleton_solver::refusal_kind::weight_count,
                                                  .loop = skeleton_solver::loop_index{1},
                                                  .index = skeleton_solver::input_edge_index{2},
                                                  .detail = ""}};
}

double make_other_nan()
{
    return std::bit_cast<double>(std::bit_cast<std::uint64_t>(std::numeric_limits<double>::quiet_NaN()) | 1U);
}

void check_changed_result(changed_result_row const& row)
{
    std::optional<skeleton_solver_oracle::case_record> const expected = make_expected_with_diagnostic();
    if (!expected)
    {
        return;
    }
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(expected->outcome));
    // The rows index the triangle's two snapshots.
    ASSERT_EQ(std::get<skeleton_solver::stepped_solve_result>(expected->outcome).snapshots.size(), 2U);
    check_changed(row, *expected);
}

template <typename Outcome>
void check_changed(changed_row<Outcome> const& row, skeleton_solver_oracle::case_record const& expected)
{
    ASSERT_TRUE(std::holds_alternative<Outcome>(expected.outcome));
    skeleton_solver::stepped_solve_outcome actual = expected.outcome;
    row.change(std::get<Outcome>(actual));
    std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(actual, expected);
    ASSERT_EQ(differences.size(), row.lines.size());
    for (std::size_t at = 0; at < differences.size(); ++at)
    {
        expected_line const& line = row.lines[at];
        EXPECT_TRUE(differences[at].starts_with(line.place.value + ": actual ")) << differences[at];
        if (line.whole)
        {
            EXPECT_EQ(differences[at], line.whole->value);
        }
    }
}

void check_equal_solved()
{
    std::optional<skeleton_solver_oracle::case_record> const expected = make_expected_with_diagnostic();
    if (!expected)
    {
        return;
    }
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(expected->outcome, *expected).empty());
}

void check_equal_refused()
{
    skeleton_solver_oracle::case_record const expected = make_refused_record();
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(expected.outcome, expected).empty());
}

// A detail is for people and no contract, and a record holds none.
void check_ignored_details()
{
    std::optional<skeleton_solver_oracle::case_record> const expected = make_expected_with_diagnostic();
    if (!expected)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome actual = expected->outcome;
    std::get<skeleton_solver::stepped_solve_result>(actual).result.diagnostics[0].detail = "worded for a person";
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(actual, *expected).empty());
    skeleton_solver_oracle::case_record const refused = make_refused_record();
    skeleton_solver::stepped_solve_outcome refusal = refused.outcome;
    std::get<skeleton_solver::input_refusal>(refusal).detail = "worded for a person";
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(refusal, refused).empty());
}

void check_nans()
{
    std::optional<skeleton_solver_oracle::case_record> expected = make_expected_with_diagnostic();
    if (!expected)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome actual = expected->outcome;
    std::get<skeleton_solver::stepped_solve_result>(expected->outcome).snapshots[0].nodes[0].position.x =
        std::numeric_limits<double>::quiet_NaN();
    std::get<skeleton_solver::stepped_solve_result>(actual).snapshots[0].nodes[0].position.x = make_other_nan();
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(actual, *expected).empty());
    std::get<skeleton_solver::stepped_solve_result>(actual).snapshots[0].nodes[0].position.x = 0;
    ASSERT_EQ(skeleton_solver_oracle::find_outcome_differences(actual, *expected).size(), 1U);
}

void check_outcome_kinds()
{
    std::optional<skeleton_solver_oracle::case_record> const solved = make_expected_with_diagnostic();
    if (!solved)
    {
        return;
    }
    skeleton_solver_oracle::case_record const refused = make_refused_record();
    std::vector<std::string> const solved_for_refused =
        skeleton_solver_oracle::find_outcome_differences(solved->outcome, refused);
    ASSERT_EQ(solved_for_refused.size(), 1U);
    EXPECT_EQ(solved_for_refused[0], "outcome: actual solved, expected refused");
    std::vector<std::string> const refused_for_solved =
        skeleton_solver_oracle::find_outcome_differences(refused.outcome, *solved);
    ASSERT_EQ(refused_for_solved.size(), 1U);
    EXPECT_EQ(refused_for_solved[0], "outcome: actual refused, expected solved");
}

// The reading is of the record alone: the last outcome holds the record's own values, which no solve returns.
void check_recorded_values()
{
    std::optional<skeleton_solver_oracle::case_record> expected = make_expected_with_diagnostic();
    if (!expected)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome actual = expected->outcome;
    auto& recorded = std::get<skeleton_solver::stepped_solve_result>(expected->outcome);
    auto& settled = std::get<skeleton_solver::stepped_solve_result>(actual);
    recorded.snapshots[0].nodes[0].position = {.x = -0.0, .y = -0.0};
    settled.snapshots[0].nodes[0].position = {.x = 0.0, .y = 0.0};
    recorded.snapshots[0].edges[0].basis.x = -0.0;
    settled.snapshots[0].edges[0].basis.x = 0.0;
    recorded.result.graph.interior_edges[0].length = skeleton_solver::length{-0.0};
    settled.result.graph.interior_edges[0].length = skeleton_solver::length{0.0};
    recorded.result.graph.interior_edges[0].max_offset =
        skeleton_solver::offset_time{std::numeric_limits<double>::infinity()};
    settled.result.graph.interior_edges[0].max_offset = std::nullopt;
    recorded.result.graph.interior_edges[1].max_offset = skeleton_solver::offset_time{-0.0};
    settled.result.graph.interior_edges[1].max_offset = skeleton_solver::offset_time{0.0};
    recorded.result.diagnostics[0].causality =
        skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::clearance,
                                          .element_id = skeleton_solver::node_id{1},
                                          .magnitude = -0.0};
    settled.result.diagnostics[0].causality =
        skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::clearance,
                                          .element_id = skeleton_solver::node_id{1},
                                          .magnitude = 0.0};
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(actual, *expected), std::vector<std::string>{});
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(expected->outcome, *expected).size(), 7U);
}
}
}
