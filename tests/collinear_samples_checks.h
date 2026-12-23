#pragma once

#include "solve_arcs.h"

#include <string>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

namespace skeleton_solver_tests::detail
{
// The collinear samples' correct result: the bare shape's eight arcs, divided only where a sample's arc meets one, and
// one arc from each sample to them.
[[nodiscard]] std::vector<std::string> find_collinear_sample_breaches(skeleton_solver::graph const& solved,
                                                                      rounding_bar bar);
}
