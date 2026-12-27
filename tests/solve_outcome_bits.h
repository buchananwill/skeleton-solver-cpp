#pragma once

#include <skeleton_solver/stepped_solve_result.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests
{
// One entry for each count, id, flag and number of the outcome, and none for a `detail`, which is no contract, so two
// outcomes give equal lists exactly when they are the same by bits. A number is written as the 16 lower-case hex digits
// of its eight bytes in little-endian order, as the Godot package's transcripts write it.
[[nodiscard]] std::vector<std::string> list_outcome_bits(skeleton_solver::stepped_solve_outcome const& outcome);
}
