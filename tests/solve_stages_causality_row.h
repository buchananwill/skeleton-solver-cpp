#pragma once

#include "solve_stages_causality_checks.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
inline constexpr skeleton_solver::perceptual_floor_length default_floor{1e-6};
inline constexpr skeleton_solver::to_unit_factor caller_units{1};

struct causality_row
{
    std::string name;
    skeleton_solver::graph scene;
    std::vector<expected_violation> expected;
    skeleton_solver::perceptual_floor_length floor{default_floor};
    skeleton_solver::to_unit_factor to_unit{caller_units};
    magnitude_comparison comparison{magnitude_comparison::same_bits};
};
}
