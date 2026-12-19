#pragma once

#include <string>

namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver_oracle::detail
{
struct difference_log;

// Every difference of one graph from another, each place named from `place`.
void compare_graphs(difference_log& log, std::string const& place, skeleton_solver::graph const& actual,
                    skeleton_solver::graph const& expected);
}
