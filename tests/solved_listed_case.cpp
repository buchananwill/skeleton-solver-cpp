#include "solved_listed_case.h"

#include "case_solve.h"
#include "solve_case_list.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <utility>
#include <variant>

namespace skeleton_solver_tests::detail
{
std::optional<solved_case> solve_listed_case(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> record = read_listed_case(listed);
    if (!record)
    {
        return std::nullopt;
    }
    skeleton_solver::stepped_solve_outcome outcome = solve_case(record->input);
    if (!std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        ADD_FAILURE() << "a refusal where a solve was expected";
        return std::nullopt;
    }
    return solved_case{.record = std::move(*record),
                       .solve = std::get<skeleton_solver::stepped_solve_result>(std::move(outcome))};
}
}
