#pragma once

#include <skeleton_solver/stepped_solve_result.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>

namespace skeleton_solver_tests::detail
{
struct listed_case;

struct solved_case
{
    skeleton_solver_oracle::case_record record;
    skeleton_solver::stepped_solve_result solve;
};

// The listed case read and solved, or nothing and a test failure where it cannot be read or is refused.
[[nodiscard]] std::optional<solved_case> solve_listed_case(listed_case const& listed);
}
