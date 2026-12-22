#pragma once

#include <memory>
#include <optional>
#include <skeleton_solver_demo/solved_outcome.h>
#include <thread>

namespace skeleton_solver_demo
{
struct solve_input;

namespace detail
{
struct solve_boxes;
}

struct solve_worker
{
    std::shared_ptr<detail::solve_boxes> boxes; // shared with the thread
    solve_generation newest;                    // the last given out
    std::jthread thread;                        // its destruction requests the stop and joins
};

[[nodiscard]] solve_worker start_solve_worker();
// Waits for no solve.
[[nodiscard]] solve_generation request_solve(solve_worker& worker, solve_input input);
// Never blocks.
[[nodiscard]] std::optional<solved_outcome> poll_solve(solve_worker& worker);
}
