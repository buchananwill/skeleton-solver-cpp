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
// dates its nodes and measures its distances itself; it shares production's scalar and vector operations, its wall and
// arrival types and `compute_angular_resolution`.
namespace skeleton_solver_tests::detail
{
// One finding per violation, ordered by oracle and then by id. The floor is in unit space, and `to_unit` carries the
// graph's lengths there.
[[nodiscard]] std::vector<std::string> find_causality_breaches(skeleton_solver::graph const& solved,
                                                               skeleton_solver::perceptual_floor_length floor,
                                                               skeleton_solver::to_unit_factor to_unit);
}
