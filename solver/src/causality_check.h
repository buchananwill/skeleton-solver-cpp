#pragma once

#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/normalisation.h"

#include <vector>

// causality-check.ts checkWavefrontCausality: the four oracles over a finished graph, which it only reads.
namespace skeleton_solver
{
struct diagnostic;
struct graph;

namespace detail
{
// The floor is in unit space, `to_unit` carries the graph's lengths there, and each magnitude is in unit space.
[[nodiscard]] std::vector<diagnostic> find_causality_violations(graph const& solved, perceptual_floor_length floor,
                                                                to_unit_factor to_unit);
}
}
