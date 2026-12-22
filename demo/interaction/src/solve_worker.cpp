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
[[nodiscard]] std::optional<solve_request> take_request(std::stop_token const& stop, solve_boxes& boxes);
void publish_outcome(solve_boxes& boxes, solved_outcome arrived);
}

solve_worker start_solve_worker()
{
    auto const boxes = std::make_shared<detail::solve_boxes>();
    return {.boxes = boxes, .newest = solve_generation{0}, .thread = std::jthread{detail::run_solve_worker, boxes}};
}

solve_generation request_solve(solve_worker& worker, solve_input input)
{
    worker.newest = solve_generation{worker.newest.value + 1};
    // After the swap this holds what was overwritten, which is destroyed outside the lock.
    std::optional<detail::solve_request> waiting{
        detail::solve_request{.generation = worker.newest, .input = std::move(input)}};
    {
        std::lock_guard const lock{worker.boxes->guard};
        worker.boxes->request.swap(waiting);
    }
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
        publish_outcome(*boxes, {.generation = taken->generation, .outcome = solve_stepped(taken->input)});
    }
}

std::optional<solve_request> take_request(std::stop_token const& stop, solve_boxes& boxes)
{
    std::unique_lock lock{boxes.guard};
    boxes.requested.wait(lock, stop, [&boxes] { return boxes.request.has_value(); });
    if (stop.stop_requested())
    {
        return std::nullopt;
    }
    return std::exchange(boxes.request, std::nullopt);
}

void publish_outcome(solve_boxes& boxes, solved_outcome arrived)
{
    // Declared before the lock, so that what it takes back is destroyed after the lock is released.
    std::optional<solved_outcome> overwritten{std::move(arrived)};
    std::lock_guard const lock{boxes.guard};
    boxes.result.swap(overwritten);
}
}
}
