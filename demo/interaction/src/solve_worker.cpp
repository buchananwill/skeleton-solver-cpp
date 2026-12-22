#include "solve_boxes.h"

#include <memory>
#include <mutex>
#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solve_stepped.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <stop_token>
#include <thread>
#include <utility>

namespace skeleton_solver_demo
{
namespace detail
{
void run_solve_worker(std::stop_token stop, std::shared_ptr<solve_boxes> boxes);
// The waiting request, once there is one; nothing once a stop is requested.
[[nodiscard]] std::optional<solve_request> take_request(std::stop_token stop, solve_boxes& boxes);
// Puts the value in the slot that the guard is of, over whatever waits there.
template <typename Value>
void overwrite_slot(std::mutex& guard, std::optional<Value>& slot, Value value);
}

solve_worker start_solve_worker()
{
    auto const boxes = std::make_shared<detail::solve_boxes>();
    return {.boxes = boxes, .newest = solve_generation{0}, .thread = std::jthread{detail::run_solve_worker, boxes}};
}

solve_generation request_solve(solve_worker& worker, solve_input input)
{
    worker.newest = solve_generation{worker.newest.value + 1};
    detail::overwrite_slot(worker.boxes->guard, worker.boxes->request,
                           detail::solve_request{.generation = worker.newest, .input = std::move(input)});
    worker.boxes->requested.notify_one();
    return worker.newest;
}

std::optional<solved_outcome> poll_solve(solve_worker& worker)
{
    std::unique_lock const lock{worker.boxes->guard, std::try_to_lock};
    if (!lock.owns_lock())
    {
        return std::nullopt;
    }
    return std::exchange(worker.boxes->result, std::nullopt);
}

namespace detail
{
void run_solve_worker(std::stop_token stop, std::shared_ptr<solve_boxes> boxes)
{
    while (std::optional<solve_request> const taken = take_request(stop, *boxes))
    {
        overwrite_slot(boxes->guard, boxes->result,
                       solved_outcome{.generation = taken->generation, .outcome = solve_stepped(taken->input)});
    }
}

std::optional<solve_request> take_request(std::stop_token stop, solve_boxes& boxes)
{
    std::unique_lock lock{boxes.guard};
    boxes.requested.wait(lock, stop, [&boxes] { return boxes.request.has_value(); });
    if (stop.stop_requested())
    {
        return std::nullopt;
    }
    return std::exchange(boxes.request, std::nullopt);
}

template <typename Value>
void overwrite_slot(std::mutex& guard, std::optional<Value>& slot, Value value)
{
    // Declared before the lock, so that what it takes back is destroyed after the lock is released.
    std::optional<Value> overwritten{std::move(value)};
    std::lock_guard const lock{guard};
    slot.swap(overwritten);
}
}
}
