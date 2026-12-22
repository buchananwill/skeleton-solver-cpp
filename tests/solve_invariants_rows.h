#pragma once

#include "oracle_reader_outcome_rows.h"

#include <vector>

namespace skeleton_solver
{
struct solve_result;
}

// The rows of skeleton.solve_invariants: each changes the sound pentagon_house result and lists the start of each
// finding that the change must cause, in any order and among others; a row with no line changes it into another sound
// result.
namespace skeleton_solver_tests::detail
{
using changed_solve_row = changed_row<skeleton_solver::solve_result>;

[[nodiscard]] std::vector<changed_solve_row> make_changed_solve_rows();
}
