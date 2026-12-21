#pragma once

#include <skeleton_solver/floor_lengths.h>

#include <string>
#include <vector>

namespace skeleton_solver
{
struct solve_result;
}

namespace skeleton_solver_tests
{
// Read on a holed result: the arcs form one connected graph whose cycle rank is the hole count (seam S15).
// Everything wrong with a solved result as single-loop proof decision 9 lists it, one line each and none for a sound
// result: its status, ids, adjacency, culling, arcs, faces and the four causality oracles at the solve's floor.
[[nodiscard]] std::vector<std::string> find_unsoundness(skeleton_solver::solve_result const& result,
                                                        skeleton_solver::perceptual_floor_length floor);
}
