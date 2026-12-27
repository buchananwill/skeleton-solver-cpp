#pragma once

#include <string_view>

namespace skeleton_solver_tests::detail
{
struct listed_case;

// Registers the row `name`: the case's solve takes at most half the step limit, in steps and in interior edges
// (DIFF-07).
void add_step_limit_row(std::string_view name, listed_case const& listed);
}
