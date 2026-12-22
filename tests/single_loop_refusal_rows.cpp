#include "case_options.h"
#include "case_solve.h"
#include "corpus_read.h"
#include "finding_lines.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "solve_pipeline.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"
#include "trace_boundary_comparison.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/trace.h>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::stepped_solve_result;

void check_unwound_row(listed_case const& listed);
void check_several_rings_row(listed_case const& listed);
[[nodiscard]] bool has_diagnostic(std::vector<diagnostic> const& reports, diagnostic_kind kind);
void check_first_snapshot(skeleton_solver_oracle::case_record const& record, stepped_solve_result const& solved);
void check_first_boundary(listed_case const& listed, skeleton_solver_oracle::case_input const& input);

void add_unwound_rows(std::vector<listed_case> const& listed)
{
    for (listed_case const& each : listed)
    {
        if (each.shape == case_shape::unwound)
        {
            // The family's prefix is the row's feature.
            add_test("skeleton.single_loop.unwound." + each.id.value.substr(std::string{"unwound_"}.size()),
                     [each] { check_unwound_row(each); });
        }
    }
}

void add_several_rings_rows(std::vector<listed_case> const& listed)
{
    for (listed_case const& each : listed)
    {
        if (each.shape == case_shape::holed_roster)
        {
            add_test("skeleton.single_loop.several_rings." + each.id.value, [each] { check_several_rings_row(each); });
        }
    }
}

void check_unwound_row(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    ASSERT_TRUE(std::holds_alternative<stepped_solve_result>(outcome));
    auto const& solved = std::get<stepped_solve_result>(outcome);
    EXPECT_FALSE(solved.result.complete);
    EXPECT_TRUE(std::ranges::any_of(solved.result.diagnostics, skeleton_solver::is_blocking, &diagnostic::kind));
    EXPECT_EQ(solved.first_failed_snapshot.has_value(),
              has_diagnostic(solved.result.diagnostics, diagnostic_kind::step_failure));
}

void check_several_rings_row(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    ASSERT_TRUE(std::holds_alternative<stepped_solve_result>(outcome));
    auto const& solved = std::get<stepped_solve_result>(outcome);
    check_first_snapshot(*record, solved);
    check_first_boundary(listed, record->input);
    EXPECT_FALSE(solved.result.complete);
    EXPECT_TRUE(has_diagnostic(solved.result.diagnostics, diagnostic_kind::multi_ring_step_refused));
    EXPECT_TRUE(has_diagnostic(solved.result.diagnostics, diagnostic_kind::step_failure));
    EXPECT_TRUE(has_diagnostic(solved.result.diagnostics, diagnostic_kind::unresolved_edges));
}

bool has_diagnostic(std::vector<diagnostic> const& reports, diagnostic_kind kind)
{
    return std::ranges::find(reports, kind, &diagnostic::kind) != reports.end();
}

// Both outcomes are the solve's own but for snapshot 0, so the one comparison reads that snapshot alone.
void check_first_snapshot(skeleton_solver_oracle::case_record const& record, stepped_solve_result const& solved)
{
    ASSERT_TRUE(std::holds_alternative<stepped_solve_result>(record.outcome));
    auto const& recorded = std::get<stepped_solve_result>(record.outcome);
    ASSERT_FALSE(solved.snapshots.empty());
    ASSERT_FALSE(recorded.snapshots.empty());
    stepped_solve_result actual = solved;
    actual.snapshots = {solved.snapshots.front()};
    stepped_solve_result expected = solved;
    expected.snapshots = {recorded.snapshots.front()};
    std::vector<std::string> const found = skeleton_solver_oracle::find_outcome_differences(
        actual, skeleton_solver_oracle::case_record{.input = record.input, .outcome = expected});
    EXPECT_TRUE(found.empty()) << join_findings(found);
}

void check_first_boundary(listed_case const& listed, skeleton_solver_oracle::case_input const& input)
{
    std::optional<skeleton_solver_oracle::trace> const trace =
        read_parsed(listed.trace.value, skeleton_solver_oracle::read_trace);
    if (!trace)
    {
        return;
    }
    ASSERT_FALSE(trace->boundaries.empty());
    std::optional<std::vector<std::string>> found;
    skeleton_solver::detail::step_observer const observer =
        [&found, &trace](skeleton_solver::detail::solver_state const& state,
                         std::span<skeleton_solver::detail::step_input const> inputs,
                         std::span<skeleton_solver::detail::step_failure_kind const> /*failures*/) {
            if (!found)
            {
                found = find_boundary_differences(state, inputs, trace->boundaries.front());
            }
        };
    static_cast<void>(call_with_case_input(input, [&observer](std::span<skeleton_solver::vector2 const> outline,
                                                              skeleton_solver::solve_options const& options) {
        return skeleton_solver::detail::solve_observed(outline, options, observer);
    }));
    ASSERT_TRUE(found.has_value());
    EXPECT_TRUE(found->empty()) << join_findings(*found);
}
}
