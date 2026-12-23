#pragma once

#include <skeleton_solver_demo/solved_outcome.h>

namespace skeleton_solver_demo
{
struct session;
struct solve_worker;

void note_solve_request(session& changed, solve_generation generation);
// Drops an outcome of a request that the session did not make; any other is shown, current or earlier (worker 15, 16).
void take_solved_outcome(session& changed, solved_outcome arrived);
// Once a frame: requests the input as shown where no request stands for it, then polls and takes.
void update_solve(session& changed, solve_worker& worker);
// The solved origin is shown without its current outcome.
[[nodiscard]] bool is_solving(session const& shown);
}
