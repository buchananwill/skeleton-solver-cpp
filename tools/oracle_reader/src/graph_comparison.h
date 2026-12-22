#pragma once

#include <skeleton_solver_oracle/value_comparison.h>
#include <string>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver_oracle::detail
{
// Every difference of one graph from another, each place named from `place`.
void compare_graphs(std::vector<std::string>& differences, difference_place const& place,
                    skeleton_solver::graph const& actual, skeleton_solver::graph const& expected);
}
