#pragma once

#include "solver_state.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/floor_lengths.h>

#include <vector>

// The hand-written crossing states shared by the files of skeleton.solve_stages.holed_guard.
namespace skeleton_solver_tests::detail
{
inline constexpr skeleton_solver::perceptual_floor_length guard_floor{1e-6};
// Each diagonal's ends lie this far from the other's line, 3 * sqrt(2) as the guard computes it.
inline constexpr double crossing_across = 4.242640687119285;

[[nodiscard]] skeleton_solver::detail::solver_state make_crossing_diagonals_state();
[[nodiscard]] skeleton_solver::detail::solver_state make_one_loop_crossing_state();
[[nodiscard]] std::vector<skeleton_solver::diagnostic_kind>
find_guard_kinds(skeleton_solver::detail::solver_state const& state, skeleton_solver::perceptual_floor_length floor);
}
