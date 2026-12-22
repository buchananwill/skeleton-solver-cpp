// skeleton.solve_steps: a case whose bits are expectations solves to them, at every step (single-loop proof
// decisions 7, 11, 12 and 13).
#include "case_options.h"
#include "case_solve.h"
#include "corpus_read.h"
#include "finding_lines.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "solve_comparison.h"
#include "solve_pipeline.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "suites.h"
#include "test_registry.h"
#include "wavefront_invariants.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/solve_skeleton.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/trace.h>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::stepped_solve_result;

void check_step_row(listed_case const& listed);
void check_repeated_solves(skeleton_solver_oracle::case_input const& input, stepped_solve_outcome const& outcome);
// The stepped outcome with `plain` standing where its own result stands, so that one comparison reads both solves.
[[nodiscard]] stepped_solve_outcome substitute_plain_result(stepped_solve_outcome const& outcome,
                                                            skeleton_solver::solve_outcome plain);
void check_last_snapshot(skeleton_solver_oracle::case_input const& input, stepped_solve_result const& solved);
void check_boundaries(listed_case const& listed, skeleton_solver_oracle::case_input const& input);
[[nodiscard]] std::vector<std::string> find_boundary_breaches(skeleton_solver_oracle::case_input const& input);
void expect_no_findings(std::vector<std::string> const& found, std::string const& what);
}

namespace skeleton_solver_tests
{
void add_solve_steps_tests()
{
    for (detail::listed_case const& listed : detail::list_solve_cases())
    {
        if (detail::has_step_row(listed))
        {
            std::string const name =
                "skeleton.solve_steps." + std::string{detail::spell(listed.origin)} + "." + listed.id.value;
            add_test(name, [listed] { detail::check_step_row(listed); });
        }
    }
}
}

namespace skeleton_solver_tests::detail
{
void check_step_row(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    stepped_solve_outcome const outcome = solve_case(record->input);
    expect_no_findings(skeleton_solver_oracle::find_outcome_differences(outcome, *record), "against the record");
    check_repeated_solves(record->input, outcome);
    // A refusal has no snapshot and no trace.
    if (std::holds_alternative<stepped_solve_result>(outcome))
    {
        check_last_snapshot(record->input, std::get<stepped_solve_result>(outcome));
        check_boundaries(listed, record->input);
    }
}

void check_repeated_solves(skeleton_solver_oracle::case_input const& input, stepped_solve_outcome const& outcome)
{
    skeleton_solver_oracle::case_record const first{.input = input, .outcome = outcome};
    expect_no_findings(skeleton_solver_oracle::find_outcome_differences(solve_case(input), first), "a second solve");
    skeleton_solver::solve_outcome plain = call_with_case_input(
        input, [](std::span<skeleton_solver::vector2 const> outline, skeleton_solver::solve_options const& options) {
            return skeleton_solver::solve_skeleton(outline, options);
        });
    expect_no_findings(
        skeleton_solver_oracle::find_outcome_differences(substitute_plain_result(outcome, std::move(plain)), first),
        "solve_skeleton");
}

stepped_solve_outcome substitute_plain_result(stepped_solve_outcome const& outcome,
                                              skeleton_solver::solve_outcome plain)
{
    if (std::holds_alternative<skeleton_solver::input_refusal>(plain))
    {
        return std::get<skeleton_solver::input_refusal>(std::move(plain));
    }
    stepped_solve_result substituted = std::holds_alternative<stepped_solve_result>(outcome)
                                           ? std::get<stepped_solve_result>(outcome)
                                           : stepped_solve_result{};
    substituted.result = std::get<skeleton_solver::solve_result>(std::move(plain));
    return substituted;
}

void check_last_snapshot(skeleton_solver_oracle::case_input const& input, stepped_solve_result const& solved)
{
    ASSERT_FALSE(solved.snapshots.empty());
    stepped_solve_result ending_in_the_snapshot = solved;
    ending_in_the_snapshot.result.graph = solved.snapshots.back();
    skeleton_solver_oracle::case_record const expected{.input = input, .outcome = solved};
    expect_no_findings(skeleton_solver_oracle::find_outcome_differences(ending_in_the_snapshot, expected),
                       "the last snapshot");
}

void check_boundaries(listed_case const& listed, skeleton_solver_oracle::case_input const& input)
{
    std::optional<skeleton_solver_oracle::trace> const trace =
        read_parsed(listed.trace.value, skeleton_solver_oracle::read_trace);
    if (!trace)
    {
        return;
    }
    expect_no_findings(find_trace_differences(input, *trace), "against the trace");
    expect_no_findings(find_boundary_breaches(input), "the wavefront");
}

std::vector<std::string> find_boundary_breaches(skeleton_solver_oracle::case_input const& input)
{
    std::vector<std::string> breaches;
    std::size_t boundary = 0;
    skeleton_solver::detail::step_observer const observer =
        [&breaches, &boundary](skeleton_solver::detail::solver_state const& state,
                               std::span<skeleton_solver::detail::step_input const> inputs,
                               std::span<skeleton_solver::detail::step_failure_kind const> /*failures*/) {
            for (std::string const& found : find_wavefront_breaches(state, inputs))
            {
                breaches.push_back("boundary " + std::to_string(boundary) + ": " + found);
            }
            ++boundary;
        };
    // The outcome is the stepped solve's, which the record is compared with.
    static_cast<void>(call_with_case_input(input, [&observer](std::span<skeleton_solver::vector2 const> outline,
                                                              skeleton_solver::solve_options const& options) {
        return skeleton_solver::detail::solve_observed(outline, options, observer);
    }));
    return breaches;
}

void expect_no_findings(std::vector<std::string> const& found, std::string const& what)
{
    EXPECT_TRUE(found.empty()) << what << ":\n" << join_findings(found);
}
}
