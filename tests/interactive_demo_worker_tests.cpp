#include "default_floor.h"
#include "fp_environment_scope.h"
#include "interactive_demo_rows.h"
#include "solve_invariants.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <array>
#include <cfenv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solve_stepped.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::vector2;
using skeleton_solver_demo::solve_generation;
using skeleton_solver_demo::solve_input;
using skeleton_solver_demo::solve_worker;
using skeleton_solver_demo::solved_outcome;

inline constexpr std::chrono::seconds solve_deadline{60};
inline constexpr int burst_size = 1000;
// Each clockwise with y up.
inline constexpr std::array<vector2, 6> worker_l{
    {{.x = 0, .y = 0}, {.x = 0, .y = 2}, {.x = 1, .y = 2}, {.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 2, .y = 0}}};
inline constexpr std::array<vector2, 4> worker_rectangle{
    {{.x = 0, .y = 0}, {.x = 0, .y = 2}, {.x = 4, .y = 2}, {.x = 4, .y = 0}}};
inline constexpr std::array<vector2, 4> worker_square{
    {{.x = 0, .y = 0}, {.x = 0, .y = 10}, {.x = 10, .y = 10}, {.x = 10, .y = 0}}};
// Wound as the square is, so that one of the two is mis-wound where the winding is taken as given.
inline constexpr std::array<vector2, 4> worker_hole{
    {{.x = 4, .y = 4}, {.x = 4, .y = 6}, {.x = 6, .y = 6}, {.x = 6, .y = 4}}};
inline constexpr std::array<double, 4> worker_weights{2, 1, 1, 1};
inline constexpr std::array<double, 4> worker_hole_weights{1, 2, 1, 1};
inline constexpr double refused_floor = -1;

[[nodiscard]] solve_input make_outline_input(std::span<vector2 const> outline);
[[nodiscard]] solve_input make_holed_input(std::vector<double> hole_weights, skeleton_solver::winding_policy winding);
[[nodiscard]] solve_input make_scaled_l_input(int index);
void expect_same_outcome(stepped_solve_outcome const& actual, stepped_solve_outcome const& expected);
void expect_sound_where_complete(stepped_solve_outcome const& outcome);
// Passes where `solve_stepped` gives the expected outcome, and the outcome without the option differs from it.
void expect_passed(solve_input const& input, stepped_solve_outcome const& expected,
                   stepped_solve_outcome const& without);
// Polls, appending what arrives, until the generation named does; fails by name after the deadline.
void await_outcomes(solve_worker& worker, solve_generation last, std::vector<solved_outcome>& taken);
[[nodiscard]] std::optional<solved_outcome> await_solve(solve_worker& worker, solve_generation generation);
void check_destruction_after(int requests);
void check_weights_are_passed();
void check_holes_are_passed();
void check_hole_weights_are_passed();
void check_perceptual_floor_is_passed();
void check_noise_floor_is_passed();
void check_winding_is_passed();
void check_empty_input_is_refused();
void check_request_generation_and_bits();
void check_burst();
void check_empty_poll();
void check_destruction_after_none();
void check_destruction_after_one();
void check_destruction_after_two();
void check_caller_changed();
void check_creator_changed();

void add_worker_rows()
{
    add_test("skeleton.interactive_demo.worker.solve_passes_weights", check_weights_are_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_holes", check_holes_are_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_hole_weights", check_hole_weights_are_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_the_perceptual_floor", check_perceptual_floor_is_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_the_noise_floor", check_noise_floor_is_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_the_winding", check_winding_is_passed);
    add_test("skeleton.interactive_demo.worker.solve_refuses_an_empty_input", check_empty_input_is_refused);
    add_test("skeleton.interactive_demo.worker.request_generation_and_bits", check_request_generation_and_bits);
    add_test("skeleton.interactive_demo.worker.burst", check_burst);
    add_test("skeleton.interactive_demo.worker.empty_poll", check_empty_poll);
    add_test("skeleton.interactive_demo.worker.destruction_after_no_request", check_destruction_after_none);
    add_test("skeleton.interactive_demo.worker.destruction_after_one_request", check_destruction_after_one);
    add_test("skeleton.interactive_demo.worker.destruction_after_two_requests", check_destruction_after_two);
    add_test("skeleton.interactive_demo.worker_environment.caller_changed", check_caller_changed);
    add_test("skeleton.interactive_demo.worker_environment.creator_changed", check_creator_changed);
}

solve_input make_outline_input(std::span<vector2 const> outline)
{
    return {.loops = {{.vertices = {outline.begin(), outline.end()}, .weights = {}}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

solve_input make_holed_input(std::vector<double> hole_weights, skeleton_solver::winding_policy winding)
{
    return {.loops = {{.vertices = {worker_square.begin(), worker_square.end()}, .weights = {}},
                      {.vertices = {worker_hole.begin(), worker_hole.end()}, .weights = std::move(hole_weights)}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = winding};
}

solve_input make_scaled_l_input(int index)
{
    double const scale = 1 + index;
    std::vector<vector2> scaled;
    for (vector2 const vertex : worker_l)
    {
        scaled.push_back({.x = vertex.x * scale, .y = vertex.y * scale});
    }
    return make_outline_input(scaled);
}

void expect_same_outcome(stepped_solve_outcome const& actual, stepped_solve_outcome const& expected)
{
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(
                  actual, skeleton_solver_oracle::case_record{.input = {}, .outcome = expected}),
              std::vector<std::string>{});
}

void expect_sound_where_complete(stepped_solve_outcome const& outcome)
{
    bool const is_solved = std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome);
    if (is_solved && std::get<skeleton_solver::stepped_solve_result>(outcome).result.complete)
    {
        EXPECT_EQ(find_unsoundness(std::get<skeleton_solver::stepped_solve_result>(outcome).result, default_floor),
                  std::vector<std::string>{});
    }
}

void expect_passed(solve_input const& input, stepped_solve_outcome const& expected,
                   stepped_solve_outcome const& without)
{
    stepped_solve_outcome const actual = skeleton_solver_demo::solve_stepped(input);
    expect_same_outcome(actual, expected);
    expect_sound_where_complete(actual);
    EXPECT_NE(skeleton_solver_oracle::find_outcome_differences(
                  without, skeleton_solver_oracle::case_record{.input = {}, .outcome = expected}),
              std::vector<std::string>{});
}

void check_weights_are_passed()
{
    solve_input input = make_outline_input(worker_rectangle);
    input.loops.front().weights.assign(worker_weights.begin(), worker_weights.end());
    expect_passed(input,
                  skeleton_solver::solve_skeleton_stepped(worker_rectangle,
                                                          {.weights = worker_weights,
                                                           .holes = {},
                                                           .perceptual_floor = std::nullopt,
                                                           .noise_floor = std::nullopt,
                                                           .winding = skeleton_solver::winding_policy::normalise}),
                  skeleton_solver::solve_skeleton_stepped(worker_rectangle));
}

void check_holes_are_passed()
{
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = worker_hole, .weights = {}}}};
    expect_passed(
        make_holed_input({}, skeleton_solver::winding_policy::normalise),
        skeleton_solver::solve_skeleton_stepped(worker_square, {.weights = {},
                                                                .holes = holes,
                                                                .perceptual_floor = std::nullopt,
                                                                .noise_floor = std::nullopt,
                                                                .winding = skeleton_solver::winding_policy::normalise}),
        skeleton_solver::solve_skeleton_stepped(worker_square));
}

void check_hole_weights_are_passed()
{
    std::array<skeleton_solver::hole, 1> const weighted{{{.vertices = worker_hole, .weights = worker_hole_weights}}};
    std::array<skeleton_solver::hole, 1> const unweighted{{{.vertices = worker_hole, .weights = {}}}};
    expect_passed(
        make_holed_input({worker_hole_weights.begin(), worker_hole_weights.end()},
                         skeleton_solver::winding_policy::normalise),
        skeleton_solver::solve_skeleton_stepped(worker_square, {.weights = {},
                                                                .holes = weighted,
                                                                .perceptual_floor = std::nullopt,
                                                                .noise_floor = std::nullopt,
                                                                .winding = skeleton_solver::winding_policy::normalise}),
        skeleton_solver::solve_skeleton_stepped(worker_square,
                                                {.weights = {},
                                                 .holes = unweighted,
                                                 .perceptual_floor = std::nullopt,
                                                 .noise_floor = std::nullopt,
                                                 .winding = skeleton_solver::winding_policy::normalise}));
}

// A negative floor is refused, so the refusal shows that the floor arrived.
void check_perceptual_floor_is_passed()
{
    solve_input input = make_outline_input(worker_l);
    input.perceptual_floor = skeleton_solver::perceptual_floor_length{refused_floor};
    expect_passed(input,
                  skeleton_solver::solve_skeleton_stepped(
                      worker_l, {.weights = {},
                                 .holes = {},
                                 .perceptual_floor = skeleton_solver::perceptual_floor_length{refused_floor},
                                 .noise_floor = std::nullopt,
                                 .winding = skeleton_solver::winding_policy::normalise}),
                  skeleton_solver::solve_skeleton_stepped(worker_l));
}

void check_noise_floor_is_passed()
{
    solve_input input = make_outline_input(worker_l);
    input.noise_floor = skeleton_solver::noise_floor_length{refused_floor};
    expect_passed(input,
                  skeleton_solver::solve_skeleton_stepped(
                      worker_l, {.weights = {},
                                 .holes = {},
                                 .perceptual_floor = std::nullopt,
                                 .noise_floor = skeleton_solver::noise_floor_length{refused_floor},
                                 .winding = skeleton_solver::winding_policy::normalise}),
                  skeleton_solver::solve_skeleton_stepped(worker_l));
}

void check_winding_is_passed()
{
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = worker_hole, .weights = {}}}};
    expect_passed(
        make_holed_input({}, skeleton_solver::winding_policy::as_given),
        skeleton_solver::solve_skeleton_stepped(worker_square, {.weights = {},
                                                                .holes = holes,
                                                                .perceptual_floor = std::nullopt,
                                                                .noise_floor = std::nullopt,
                                                                .winding = skeleton_solver::winding_policy::as_given}),
        skeleton_solver::solve_skeleton_stepped(worker_square,
                                                {.weights = {},
                                                 .holes = holes,
                                                 .perceptual_floor = std::nullopt,
                                                 .noise_floor = std::nullopt,
                                                 .winding = skeleton_solver::winding_policy::normalise}));
}

void check_empty_input_is_refused()
{
    stepped_solve_outcome const actual = skeleton_solver_demo::solve_stepped(solve_input{});
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(actual));
    EXPECT_EQ(std::get<skeleton_solver::input_refusal>(actual).kind, skeleton_solver::refusal_kind::too_few_vertices);
}

void await_outcomes(solve_worker& worker, solve_generation last, std::vector<solved_outcome>& taken)
{
    auto const deadline = std::chrono::steady_clock::now() + solve_deadline;
    while (std::chrono::steady_clock::now() < deadline)
    {
        std::optional<solved_outcome> arrived = skeleton_solver_demo::poll_solve(worker);
        if (!arrived)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
            continue;
        }
        taken.push_back(std::move(*arrived));
        if (taken.back().generation == last)
        {
            return;
        }
    }
    ADD_FAILURE() << "no outcome of generation " << last.value << " within 60 s";
}

std::optional<solved_outcome> await_solve(solve_worker& worker, solve_generation generation)
{
    std::vector<solved_outcome> taken;
    await_outcomes(worker, generation, taken);
    bool const has_arrived = !taken.empty() && taken.back().generation == generation;
    if (!has_arrived)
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
    if (!first_arrived || !second_arrived)
    {
        return;
    }
    expect_same_outcome(first_arrived->outcome, skeleton_solver::solve_skeleton_stepped(worker_l));
    expect_same_outcome(second_arrived->outcome, skeleton_solver::solve_skeleton_stepped(worker_rectangle));
    expect_sound_where_complete(first_arrived->outcome);
    expect_sound_where_complete(second_arrived->outcome);
}

// That an overwritten request is never solved is unproved: ISSUE-worker-discarded-request-unobservable.md.
void check_burst()
{
    solve_worker worker = skeleton_solver_demo::start_solve_worker();
    std::vector<solve_generation> requested;
    std::vector<solved_outcome> taken;
    for (int index = 0; index < burst_size; ++index)
    {
        requested.push_back(skeleton_solver_demo::request_solve(worker, make_scaled_l_input(index)));
        if (std::optional<solved_outcome> arrived = skeleton_solver_demo::poll_solve(worker))
        {
            taken.push_back(std::move(*arrived));
        }
    }
    for (std::size_t at = 1; at < requested.size(); ++at)
    {
        ASSERT_GT(requested[at].value, requested[at - 1].value);
    }
    bool const has_newest = !taken.empty() && taken.back().generation == requested.back();
    if (!has_newest)
    {
        await_outcomes(worker, requested.back(), taken);
    }
    ASSERT_FALSE(taken.empty());
    EXPECT_EQ(taken.back().generation.value, requested.back().value);
    std::uint64_t previous = 0;
    for (solved_outcome const& arrived : taken)
    {
        ASSERT_GT(arrived.generation.value, previous);
        previous = arrived.generation.value;
        ASSERT_GE(arrived.generation.value, requested.front().value);
        ASSERT_LE(arrived.generation.value, requested.back().value);
        auto const index = static_cast<int>(arrived.generation.value - requested.front().value);
        expect_same_outcome(arrived.outcome, skeleton_solver_demo::solve_stepped(make_scaled_l_input(index)));
        expect_sound_where_complete(arrived.outcome);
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
        EXPECT_EQ(skeleton_solver_demo::request_solve(worker, make_scaled_l_input(index)).value, worker.newest.value);
    }
}

void check_destruction_after_none()
{
    check_destruction_after(0);
}

void check_destruction_after_one()
{
    check_destruction_after(1);
}

void check_destruction_after_two()
{
    check_destruction_after(2);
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
    if (!direct || !arrived)
    {
        return;
    }
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(*direct));
    EXPECT_EQ(std::get<skeleton_solver::input_refusal>(*direct).kind,
              skeleton_solver::refusal_kind::unsupported_floating_point_environment);
    expect_same_outcome(arrived->outcome, skeleton_solver::solve_skeleton_stepped(worker_l));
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
    if (!arrived || !*plain_solved)
    {
        ADD_FAILURE() << "a solve gave no outcome";
        return;
    }
    expect_same_outcome(arrived->outcome, **plain_solved);
    expect_sound_where_complete(arrived->outcome);
}
}
