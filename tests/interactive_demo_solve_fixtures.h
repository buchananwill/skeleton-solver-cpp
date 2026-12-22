#pragma once

#include <cstdint>

namespace skeleton_solver_demo
{
struct session;
struct solve_worker;
}

namespace skeleton_solver_tests::detail
{
// Notes a request of this generation, as `update_solve` does for the one that the worker gives out.
void request_generation(skeleton_solver_demo::session& shown, std::uint64_t generation);

// Updates the solve until the session shows its current outcome, and fails the row after 60 seconds (exit 20).
void await_current_outcome(skeleton_solver_demo::session& shown, skeleton_solver_demo::solve_worker& worker);
}
