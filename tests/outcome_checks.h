#pragma once

#include <skeleton_solver/stepped_solve_result.h>

namespace skeleton_solver
{
struct solve_result;
}

namespace skeleton_solver_tests::detail
{
// A test failure where the two differ, as the oracle's comparison reads them.
void expect_identical(skeleton_solver::stepped_solve_outcome const& actual,
                      skeleton_solver::stepped_solve_outcome const& expected);
// A test failure where the two differ by bits, a `detail` sentence aside.
void expect_identical_bits(skeleton_solver::stepped_solve_outcome const& actual,
                           skeleton_solver::stepped_solve_outcome const& expected);
// A test failure for everything wrong with the result at the default floor.
void expect_sound(skeleton_solver::solve_result const& result);
// As `expect_sound`, of an outcome that is a complete solve; a refusal or an incomplete solve passes.
void expect_sound_where_complete(skeleton_solver::stepped_solve_outcome const& outcome);
}
