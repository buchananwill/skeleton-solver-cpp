// skeleton.solve_steps: a case whose bits are expectations solves to them, at every step (single-loop proof
// decisions 7, 11, 12 and 13).
#include "case_options.h"
#include "case_solve.h"
#include "finding_lines.h"
#include "listed_trace_comparison.h"
#include "repeated_solve.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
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
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::stepped_solve_result;

void add_step_row(listed_case const& listed);
// The largest polygons of two sweeps, which stand in suites of their own (single-loop proof decision 16).
[[nodiscard]] bool is_costly_to_step(listed_case const& listed);
void check_step_row(listed_case const& listed);
void check_repeated_solves(skeleton_solver_oracle::case_input const& input, stepped_solve_outcome const& outcome);
// The stepped outcome with `plain` standing where its own result stands, so that one comparison reads both solves.
[[nodiscard]] stepped_solve_outcome substitute_plain_result(stepped_solve_outcome const& outcome,
                                                            skeleton_solver::solve_outcome plain);
void check_last_snapshot(skeleton_solver_oracle::case_input const& input, stepped_solve_result const& solved);
void check_boundaries(listed_case const& listed, skeleton_solver_oracle::case_input const& input);
}

namespace skeleton_solver_tests
{
void add_solve_steps_tests()
{
    std::vector<std::string> const known_reds = detail::list_known_red_rows();
    for (detail::listed_case const& listed : detail::list_solve_cases())
    {
        if (detail::has_step_row(listed, known_reds))
        {
            detail::add_step_row(listed);
        }
    }
}
}

namespace skeleton_solver_tests::detail
{
void add_step_row(listed_case const& listed)
{
    std::string_view const suite = is_costly_to_step(listed) ? "solve_steps_large" : "solve_steps";
    add_test(make_row_name(suite, listed), [listed] { check_step_row(listed); });
}

bool is_costly_to_step(listed_case const& listed)
{
    std::string_view const name = listed.name.value;
    bool const is_widest_jitter =
        name.find("_plus_k9_") != std::string_view::npos || name.find("_plus_k10_") != std::string_view::npos;
    // `regular_<sides>`, whose two-figure side counts order as text.
    bool const is_many_sided = listed.id.value.starts_with("sweep_regular_")
                               && name.size() == std::string_view{"regular_00"}.size() && name > "regular_48";
    return is_widest_jitter || is_many_sided;
}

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
    expect_identical_second_solve(input, outcome);
    skeleton_solver_oracle::case_record const first{.input = input, .outcome = outcome};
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
    // One solve is read by both, against the trace and against W1 to W4.
    std::optional<std::vector<std::string>> const differences = find_listed_trace_differences(listed, input, observer);
    if (!differences)
    {
        return;
    }
    expect_no_findings(*differences, "against the trace");
    expect_no_findings(breaches, "the wavefront");
}
}
