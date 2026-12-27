#pragma once

#include <skeleton_solver/stepped_solve_result.h>

// The holed solve of skeleton.solve_stages whose one blocking diagnostic is the holed guard's (proof 14).
namespace skeleton_solver_tests::detail
{
// Scan 2072 of upstream's holed-guard.test.ts at 6ae0121, coordinates and weights verbatim: a weighted holed solve
// whose interior edges 27 and 29 run to node 19 backwards in time, with nothing else blocking.
[[nodiscard]] skeleton_solver::stepped_solve_outcome solve_scan_2072();
}
