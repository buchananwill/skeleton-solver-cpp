#include "interactive_demo_solve_fixtures.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <thread>

namespace skeleton_solver_tests::detail
{
void request_generation(skeleton_solver_demo::session& shown, std::uint64_t generation)
{
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{generation});
}

void await_current_outcome(skeleton_solver_demo::session& shown, skeleton_solver_demo::solve_worker& worker)
{
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    while (skeleton_solver_demo::is_solving(shown))
    {
        ASSERT_TRUE(std::chrono::steady_clock::now() < deadline) << "no current outcome arrived";
        skeleton_solver_demo::update_solve(shown, worker);
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
}
}
