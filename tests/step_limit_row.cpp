#include "step_limit_row.h"

#include "case_observation.h"
#include "solve_case_list.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <string_view>
#include <variant>

namespace skeleton_solver_tests::detail
{
void check_step_limit_row(listed_case const& listed);

void add_step_limit_row(std::string_view name, listed_case const& listed)
{
    add_test(name, [listed] { check_step_limit_row(listed); });
}

void check_step_limit_row(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    std::size_t boundaries = 0;
    skeleton_solver::detail::step_observer const observer =
        [&boundaries](skeleton_solver::detail::solver_state const& /*state*/,
                      std::span<skeleton_solver::detail::step_input const> /*inputs*/,
                      std::span<skeleton_solver::detail::step_failure_kind const> /*failures*/,
                      std::span<skeleton_solver::detail::failure_source const> /*sources*/) { ++boundaries; };
    skeleton_solver::solve_outcome const outcome = observe_case(record->input, observer);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::solve_result>(outcome));
    skeleton_solver::graph const& solved = std::get<skeleton_solver::solve_result>(outcome).graph;
    ASSERT_GT(boundaries, std::size_t{0});
    int const limit = skeleton_solver::detail::make_step_limit(solved).value;
    // The first boundary precedes the first step.
    EXPECT_LE((boundaries - 1) * 2, static_cast<std::size_t>(limit)) << "steps";
    EXPECT_LE(solved.interior_edges.size() * 2, static_cast<std::size_t>(limit)) << "interior edges";
}
}
