#pragma once

#include <vector>

// The features of skeleton.holed, each over the cases `list_solve_cases` gives (holed proof decision 12).
namespace skeleton_solver_tests::detail
{
struct listed_case;

// `refused.<id>`: a holed case upstream refuses by name is incomplete with that refusal, a step failure and the
// unresolved edges.
void add_holed_refused_rows(std::vector<listed_case> const& listed);
// `diff_07.<id>`: a holed solve takes at most half the step limit.
void add_holed_step_limit_rows(std::vector<listed_case> const& listed);
// `demo.<id>`: the solved scene of a holed green step row draws as its replay does.
void add_holed_demo_rows(std::vector<listed_case> const& listed);
}
