#pragma once

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/normalisation.h>

#include <string>
#include <vector>

namespace skeleton_solver
{
struct graph;
}

// The test's own copy of the four causality oracles (single-loop proof decision 9, last bullet), ported from
// causality-check.ts and kept apart from the production check so that a defect of one does not hide in the other. It
// shares only the dating primitives of wall-time.ts and the scalar helpers, as upstream's two copies do.
namespace skeleton_solver_tests::detail
{
// One finding per violation, ordered by oracle and then by id. The floor is in unit space, and `to_unit` carries the
// graph's lengths there; the graph's ids are range-checked first.
[[nodiscard]] std::vector<std::string> find_causality_breaches(skeleton_solver::graph const& solved,
                                                               skeleton_solver::perceptual_floor_length floor,
                                                               skeleton_solver::to_unit_factor to_unit);
}
