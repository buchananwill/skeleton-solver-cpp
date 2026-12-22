#include "boundary_checks.h"
#include "fp_environment_scope.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_worker_rows.h"
#include "outcome_checks.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cfenv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::vector2;
using skeleton_solver_demo::solve_generation;
using skeleton_solver_demo::solve_worker;
using skeleton_solver_demo::solved_outcome;

inline constexpr std::chrono::seconds solve_deadline{60};
inline constexpr int burst_size = 1000;

struct destruction_row
{
    std::string_view name;
    int requests;
};

inline constexpr std::array<destruction_row, 3> destruction_rows{{{.name = "no_request", .requests = 0},
                                                                  {.name = "one_request", .requests = 1},
                                                                  {.name = "two_requests", .requests = 2}}};

// The L, scaled by one more than the index.
[[nodiscard]] std::vector<vector2> make_scaled_l(int index);
[[nodiscard]] bool is_last_taken(std::span<solved_outcome const> taken, solve_generation last);
// Polls, appending what arrives, until the last taken is of the generation named; fails by name after the deadline.
[[nodiscard]] bool await_outcomes(solve_worker& worker, solve_generation last, std::vector<solved_outcome>& taken);
[[nodiscard]] std::optional<solved_outcome> await_solve(solve_worker& worker, solve_generation generation);
// Requests the scaled Ls one upon another, taking what a poll gives between them.
[[nodiscard]] std::vector<solve_generation> request_burst(solve_worker& worker, std::vector<solved_outcome>& taken);
void expect_solve_of_its_request(solved_outcome const& arrived, std::span<solve_generation const> requested);
void check_destruction_after(int requests);
void check_request_generation_and_bits();
void check_burst();
void check_empty_poll();
void check_caller_changed();
void check_creator_changed();

void add_worker_rows()
{
    add_test("skeleton.interactive_demo.worker.request_generation_and_bits", check_request_generation_and_bits);
    add_test("skeleton.interactive_demo.worker.burst", check_burst);
    add_test("skeleton.interactive_demo.worker.empty_poll", check_empty_poll);
    for (destruction_row const& row : destruction_rows)
    {
        add_test("skeleton.interactive_demo.worker.destruction_after_" + std::string{row.name},
                 [requests = row.requests] { check_destruction_after(requests); });
    }
    add_test("skeleton.interactive_demo.worker_environment.caller_changed", check_caller_changed);
    add_test("skeleton.interactive_demo.worker_environment.creator_changed", check_creator_changed);
}

std::vector<vector2> make_scaled_l(int index)
{
    double const scale = 1 + index;
    std::vector<vector2> scaled;
    for (vector2 const vertex : worker_l)
    {
        scaled.push_back({.x = vertex.x * scale, .y = vertex.y * scale});
    }
    return scaled;
}

bool is_last_taken(std::span<solved_outcome const> taken, solve_generation last)
{
    return !taken.empty() && taken.back().generation == last;
}

bool await_outcomes(solve_worker& worker, solve_generation last, std::vector<solved_outcome>& taken)
{
    auto const deadline = std::chrono::steady_clock::now() + solve_deadline;
    while (!is_last_taken(taken, last))
    {
        if (std::chrono::steady_clock::now() >= deadline)
        {
            ADD_FAILURE() << "no outcome of generation " << last.value << " within " << solve_deadline.count() << " s";
            return false;
        }
        if (std::optional<solved_outcome> arrived = skeleton_solver_demo::poll_solve(worker))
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

std::optional<solved_outcome> await_solve(solve_worker& worker, solve_generation generation)
{
    std::vector<solved_outcome> taken;
    if (!await_outcomes(worker, generation, taken))
    {
        return std::nullopt;
    }
    return std::move(taken.back());
}

void check_request_generation_and_bits()
{
    solve_worker worker = skeleton_solver_demo::start_solve_worker();
    solve_generation const first = skeleton_solver_demo::request_solve(worker, make_outline_input(worker_l));
    std::optional<solved_outcome> const first_arrived = await_solve(worker, first);
    solve_generation const second = skeleton_solver_demo::request_solve(worker, make_outline_input(worker_rectangle));
    std::optional<solved_outcome> const second_arrived = await_solve(worker, second);
    EXPECT_GT(second.value, first.value);
    bool const is_missing = !first_arrived || !second_arrived;
    if (is_missing)
    {
        return;
    }
    expect_identical(first_arrived->outcome, skeleton_solver::solve_skeleton_stepped(worker_l));
    expect_identical(second_arrived->outcome, skeleton_solver::solve_skeleton_stepped(worker_rectangle));
    expect_sound_where_complete(first_arrived->outcome);
    expect_sound_where_complete(second_arrived->outcome);
}

std::vector<solve_generation> request_burst(solve_worker& worker, std::vector<solved_outcome>& taken)
{
    std::vector<solve_generation> requested;
    for (int index = 0; index < burst_size; ++index)
    {
        requested.push_back(skeleton_solver_demo::request_solve(worker, make_outline_input(make_scaled_l(index))));
        if (std::optional<solved_outcome> arrived = skeleton_solver_demo::poll_solve(worker))
        {
            taken.push_back(std::move(*arrived));
        }
    }
    return requested;
}

void expect_solve_of_its_request(solved_outcome const& arrived, std::span<solve_generation const> requested)
{
    ASSERT_GE(arrived.generation.value, requested.front().value);
    ASSERT_LE(arrived.generation.value, requested.back().value);
    auto const index = static_cast<int>(arrived.generation.value - requested.front().value);
    expect_identical(arrived.outcome, skeleton_solver::solve_skeleton_stepped(make_scaled_l(index)));
    expect_sound_where_complete(arrived.outcome);
}

// That an overwritten request is never solved, and that a newer outcome overwrites one not taken, are unproved:
// ISSUE-worker-discarded-request-unobservable.md.
void check_burst()
{
    solve_worker worker = skeleton_solver_demo::start_solve_worker();
    std::vector<solved_outcome> taken;
    std::vector<solve_generation> const requested = request_burst(worker, taken);
    for (std::size_t at = 1; at < requested.size(); ++at)
    {
        ASSERT_GT(requested[at].value, requested[at - 1].value);
    }
    ASSERT_TRUE(await_outcomes(worker, requested.back(), taken));
    std::uint64_t previous = 0;
    for (solved_outcome const& arrived : taken)
    {
        ASSERT_GT(arrived.generation.value, previous);
        previous = arrived.generation.value;
        expect_solve_of_its_request(arrived, requested);
    }
}

void check_empty_poll()
{
    solve_worker worker = skeleton_solver_demo::start_solve_worker();
    EXPECT_FALSE(skeleton_solver_demo::poll_solve(worker).has_value());
    solve_generation const requested = skeleton_solver_demo::request_solve(worker, make_outline_input(worker_l));
    ASSERT_TRUE(await_solve(worker, requested).has_value());
    EXPECT_FALSE(skeleton_solver_demo::poll_solve(worker).has_value());
}

// That a stopped worker's waiting request is never solved is unproved:
// ISSUE-worker-discarded-request-unobservable.md.
void check_destruction_after(int requests)
{
    solve_worker worker = skeleton_solver_demo::start_solve_worker();
    for (int index = 0; index < requests; ++index)
    {
        solve_generation const previous = worker.newest;
        solve_generation const requested =
            skeleton_solver_demo::request_solve(worker, make_outline_input(make_scaled_l(index)));
        EXPECT_GT(requested.value, previous.value);
    }
}

void check_caller_changed()
{
    solve_worker worker = skeleton_solver_demo::start_solve_worker();
    std::optional<stepped_solve_outcome> direct;
    std::optional<solved_outcome> arrived;
    {
        fp_environment_scope const scope;
        ASSERT_EQ(std::fesetround(FE_UPWARD), 0);
        solve_generation const requested = skeleton_solver_demo::request_solve(worker, make_outline_input(worker_l));
        direct = skeleton_solver::solve_skeleton_stepped(worker_l);
        arrived = await_solve(worker, requested);
    }
    bool const is_missing = !direct || !arrived;
    if (is_missing)
    {
        return;
    }
    expect_refused_as(*direct,
                      make_expected_refusal(skeleton_solver::refusal_kind::unsupported_floating_point_environment));
    expect_identical(arrived->outcome, skeleton_solver::solve_skeleton_stepped(worker_l));
    expect_sound_where_complete(arrived->outcome);
}

void check_creator_changed()
{
    auto const plain_solved = std::make_shared<std::optional<stepped_solve_outcome>>();
    std::optional<solved_outcome> arrived;
    {
        fp_environment_scope const scope;
        ASSERT_EQ(std::fesetround(FE_UPWARD), 0);
        solve_worker worker = skeleton_solver_demo::start_solve_worker();
        std::jthread const plain{[plain_solved] { *plain_solved = skeleton_solver::solve_skeleton_stepped(worker_l); }};
        arrived = await_solve(worker, skeleton_solver_demo::request_solve(worker, make_outline_input(worker_l)));
    }
    bool const is_missing = !arrived || !*plain_solved;
    if (is_missing)
    {
        ADD_FAILURE() << "a solve gave no outcome";
        return;
    }
    expect_identical(arrived->outcome, **plain_solved);
    expect_sound_where_complete(arrived->outcome);
}
}
