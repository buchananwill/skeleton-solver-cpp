#include "bisection.h"
#include "boundary.h"
#include "boundary_checks.h"
#include "case_row_checks.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_step_limit_row(listed_case const& listed);
void check_exhausted_solve(listed_case const& listed);

void add_step_limit_rows(std::vector<listed_case> const& listed)
{
    for (listed_case const& each : listed)
    {
        if (is_solved_single_loop(each))
        {
            add_step_limit_row(each);
        }
    }
    // Twelve walls, so that bisectors remain after the first step.
    std::optional<listed_case> const long_solve = find_listed_case(listed, "single_asymmetric_dumbbell");
    if (long_solve)
    {
        add_test("skeleton.single_loop.diff_07.exhausted",
                 [exhausted = *long_solve] { check_exhausted_solve(exhausted); });
    }
}

void add_step_limit_row(listed_case const& listed)
{
    add_test(make_suite_name("single_loop_diff_07", listed) + "." + listed.id.value,
             [listed] { check_step_limit_row(listed); });
}

void check_exhausted_solve(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    skeleton_solver::detail::boundary_outcome const prepared = prepare_case(record->input);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::detail::prepared_boundary>(prepared));
    skeleton_solver::detail::solver_state state =
        skeleton_solver::detail::make_solver_state(std::get<skeleton_solver::detail::prepared_boundary>(prepared));
    skeleton_solver::detail::initialise_wavefront(state);
    std::vector<std::vector<skeleton_solver::detail::step_failure_kind>> failures_at;
    std::size_t inputs_left = 0;
    skeleton_solver::detail::step_observer const observer =
        [&failures_at, &inputs_left](skeleton_solver::detail::solver_state const& /*state*/,
                                     std::span<skeleton_solver::detail::step_input const> inputs,
                                     std::span<skeleton_solver::detail::step_failure_kind const> failures) {
            failures_at.emplace_back(failures.begin(), failures.end());
            inputs_left = inputs.size();
        };
    std::vector<skeleton_solver::detail::step_failure_kind> const failures =
        skeleton_solver::detail::drive_steps(state, skeleton_solver::detail::step_limit{1}, observer);
    std::vector<skeleton_solver::detail::step_failure_kind> const exhaustion{
        skeleton_solver::detail::step_failure_kind::step_limit_reached};
    EXPECT_EQ(failures, exhaustion);
    ASSERT_EQ(failures_at.size(), std::size_t{2});
    EXPECT_EQ(failures_at.back(), exhaustion);
    EXPECT_EQ(inputs_left, std::size_t{0});
}
}
