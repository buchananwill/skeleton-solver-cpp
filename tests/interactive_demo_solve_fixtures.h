#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <skeleton_solver_demo/solved_outcome.h>
#include <span>
#include <vector>

namespace skeleton_solver_demo
{
struct session;
struct solve_worker;
}

namespace skeleton_solver_tests::detail
{
inline constexpr std::chrono::seconds solve_deadline{60};

// Notes a request of this generation, as `update_solve` does for the one that the worker gives out.
void request_generation(skeleton_solver_demo::session& shown, std::uint64_t generation);

// Updates the solve until the session shows its current outcome, and fails the row after the deadline (exit 20).
void await_current_outcome(skeleton_solver_demo::session& shown, skeleton_solver_demo::solve_worker& worker);

[[nodiscard]] bool is_last_taken(std::span<skeleton_solver_demo::solved_outcome const> taken,
                                 skeleton_solver_demo::solve_generation last);
// Polls, appending what arrives, until the last taken is of the generation named; fails by name after the deadline.
[[nodiscard]] bool await_outcomes(skeleton_solver_demo::solve_worker& worker,
                                  skeleton_solver_demo::solve_generation last,
                                  std::vector<skeleton_solver_demo::solved_outcome>& taken);
[[nodiscard]] std::optional<skeleton_solver_demo::solved_outcome>
await_solve(skeleton_solver_demo::solve_worker& worker, skeleton_solver_demo::solve_generation generation);
}
