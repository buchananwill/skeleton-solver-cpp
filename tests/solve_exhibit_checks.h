#pragma once

#include <string>
#include <vector>

namespace skeleton_solver
{
struct solve_result;
}

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests::detail
{
struct listed_case;

// What the exhibit's issue note gives as its correct result beyond soundness (single-loop proof decision 19), one line
// for each breach, and none for a case that is no exhibit with such a rule.
[[nodiscard]] std::vector<std::string> find_exhibit_breaches(listed_case const& listed,
                                                             skeleton_solver_oracle::case_input const& input,
                                                             skeleton_solver::solve_result const& result);
}
