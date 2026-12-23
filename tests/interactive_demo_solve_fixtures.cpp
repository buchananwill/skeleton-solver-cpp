#include "interactive_demo_solve_fixtures.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <span>
#include <thread>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
void request_generation(skeleton_solver_demo::session& shown, std::uint64_t generation)
{
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{generation});
}

void await_current_outcome(skeleton_solver_demo::session& shown, skeleton_solver_demo::solve_worker& worker)
{
    auto const deadline = std::chrono::steady_clock::now() + solve_deadline;
    while (skeleton_solver_demo::is_solving(shown))
    {
        ASSERT_TRUE(std::chrono::steady_clock::now() < deadline) << "no current outcome arrived";
        skeleton_solver_demo::update_solve(shown, worker);
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
}

bool is_last_taken(std::span<skeleton_solver_demo::solved_outcome const> taken,
                   skeleton_solver_demo::solve_generation last)
{
    return !taken.empty() && taken.back().generation == last;
}

bool await_outcomes(skeleton_solver_demo::solve_worker& worker, skeleton_solver_demo::solve_generation last,
                    std::vector<skeleton_solver_demo::solved_outcome>& taken)
{
    auto const deadline = std::chrono::steady_clock::now() + solve_deadline;
    while (!is_last_taken(taken, last))
    {
        if (std::chrono::steady_clock::now() >= deadline)
        {
            ADD_FAILURE() << "no outcome of generation " << last.value << " within " << solve_deadline.count() << " s";
            return false;
        }
        if (std::optional<skeleton_solver_demo::solved_outcome> arrived = skeleton_solver_demo::poll_solve(worker))
        {
            taken.push_back(std::move(*arrived));
        }
        else
        {
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
    }
    return true;
}

std::optional<skeleton_solver_demo::solved_outcome> await_solve(skeleton_solver_demo::solve_worker& worker,
                                                                skeleton_solver_demo::solve_generation generation)
{
    std::vector<skeleton_solver_demo::solved_outcome> taken;
    if (!await_outcomes(worker, generation, taken))
    {
        return std::nullopt;
    }
    return std::move(taken.back());
}
}
