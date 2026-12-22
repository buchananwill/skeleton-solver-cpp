#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solved_outcome.h>

namespace skeleton_solver_demo::detail
{
struct solve_request
{
    solve_generation generation;
    solve_input input;
};

struct solve_boxes
{
    std::mutex guard; // of both boxes
    std::condition_variable_any requested;
    std::optional<solve_request> request; // one slot
    std::optional<solved_outcome> result; // one slot
};
}
