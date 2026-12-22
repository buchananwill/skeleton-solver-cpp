#include "boundary_checks.h"
#include "interactive_demo_edit_rows.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_worker_rows.h"
#include "outcome_checks.h"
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
#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solve_stepped.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::vector2;
using skeleton_solver_demo::solve_input;

inline constexpr std::array<vector2, 4> worker_square{
    {{.x = 0, .y = 0}, {.x = 0, .y = 10}, {.x = 10, .y = 10}, {.x = 10, .y = 0}}};
// Wound as the square is, so that one of the two is mis-wound where the winding is taken as given.
inline constexpr std::array<vector2, 4> worker_hole{
    {{.x = 4, .y = 4}, {.x = 4, .y = 6}, {.x = 6, .y = 6}, {.x = 6, .y = 4}}};
// The outline of `make_square_with_options`.
inline constexpr std::array<vector2, 4> floor_square{{corner_a, corner_b, corner_c, corner_d}};
inline constexpr std::array<double, 4> worker_weights{2, 1, 1, 1};
inline constexpr std::array<double, 4> worker_hole_weights{1, 2, 1, 1};
inline constexpr double refused_floor = -1;

struct passing_row
{
    solve_input input;
    stepped_solve_outcome expected; // of the library, given the option
    stepped_solve_outcome without;  // of the library, not given it
};

[[nodiscard]] solve_input make_holed_square_input(std::vector<double> hole_weights,
                                                  skeleton_solver::winding_policy winding);
// Passes where `solve_stepped` gives the expected outcome, and the outcome without the option differs from it.
void expect_passed(passing_row const& row);
void check_weights_are_passed();
void check_holes_are_passed();
void check_hole_weights_are_passed();
// A negative floor is refused, so the refusal shows that the floor arrived.
void check_floors_are_passed(std::optional<skeleton_solver::perceptual_floor_length> perceptual,
                             std::optional<skeleton_solver::noise_floor_length> noise);
void check_winding_is_passed();
void check_empty_input_is_refused();

void add_solve_stepped_rows()
{
    add_test("skeleton.interactive_demo.worker.solve_passes_weights", check_weights_are_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_holes", check_holes_are_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_hole_weights", check_hole_weights_are_passed);
    add_test("skeleton.interactive_demo.worker.solve_passes_the_perceptual_floor",
             [] { check_floors_are_passed(skeleton_solver::perceptual_floor_length{refused_floor}, std::nullopt); });
    add_test("skeleton.interactive_demo.worker.solve_passes_the_noise_floor",
             [] { check_floors_are_passed(std::nullopt, skeleton_solver::noise_floor_length{refused_floor}); });
    add_test("skeleton.interactive_demo.worker.solve_passes_the_winding", check_winding_is_passed);
    add_test("skeleton.interactive_demo.worker.solve_refuses_an_empty_input", check_empty_input_is_refused);
}

solve_input make_outline_input(std::span<vector2 const> outline)
{
    return make_loops_input({{.vertices = {outline.begin(), outline.end()}, .weights = {}}});
}

solve_input make_holed_square_input(std::vector<double> hole_weights, skeleton_solver::winding_policy winding)
{
    return {.loops = {{.vertices = {worker_square.begin(), worker_square.end()}, .weights = {}},
                      {.vertices = {worker_hole.begin(), worker_hole.end()}, .weights = std::move(hole_weights)}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = winding};
}

void expect_passed(passing_row const& row)
{
    stepped_solve_outcome const actual = skeleton_solver_demo::solve_stepped(row.input);
    expect_identical(actual, row.expected);
    expect_sound_where_complete(actual);
    expect_sound_where_complete(row.without);
    EXPECT_NE(skeleton_solver_oracle::find_outcome_differences(
                  row.without, skeleton_solver_oracle::case_record{.input = {}, .outcome = row.expected}),
              std::vector<std::string>{});
}

void check_weights_are_passed()
{
    expect_passed({.input = make_loops_input({{.vertices = {worker_rectangle.begin(), worker_rectangle.end()},
                                               .weights = {worker_weights.begin(), worker_weights.end()}}}),
                   .expected = skeleton_solver::solve_skeleton_stepped(
                       worker_rectangle, {.weights = worker_weights,
                                          .holes = {},
                                          .perceptual_floor = std::nullopt,
                                          .noise_floor = std::nullopt,
                                          .winding = skeleton_solver::winding_policy::normalise}),
                   .without = skeleton_solver::solve_skeleton_stepped(worker_rectangle)});
}

void check_holes_are_passed()
{
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = worker_hole, .weights = {}}}};
    expect_passed({.input = make_holed_square_input({}, skeleton_solver::winding_policy::normalise),
                   .expected = skeleton_solver::solve_skeleton_stepped(worker_square, make_holed_options(holes)),
                   .without = skeleton_solver::solve_skeleton_stepped(worker_square)});
}

void check_hole_weights_are_passed()
{
    std::array<skeleton_solver::hole, 1> const weighted{{{.vertices = worker_hole, .weights = worker_hole_weights}}};
    std::array<skeleton_solver::hole, 1> const unweighted{{{.vertices = worker_hole, .weights = {}}}};
    expect_passed({.input = make_holed_square_input({worker_hole_weights.begin(), worker_hole_weights.end()},
                                                    skeleton_solver::winding_policy::normalise),
                   .expected = skeleton_solver::solve_skeleton_stepped(worker_square, make_holed_options(weighted)),
                   .without = skeleton_solver::solve_skeleton_stepped(worker_square, make_holed_options(unweighted))});
}

void check_floors_are_passed(std::optional<skeleton_solver::perceptual_floor_length> perceptual,
                             std::optional<skeleton_solver::noise_floor_length> noise)
{
    expect_passed({.input = make_square_with_options(perceptual, noise, skeleton_solver::winding_policy::normalise),
                   .expected = skeleton_solver::solve_skeleton_stepped(
                       floor_square, {.weights = {},
                                      .holes = {},
                                      .perceptual_floor = perceptual,
                                      .noise_floor = noise,
                                      .winding = skeleton_solver::winding_policy::normalise}),
                   .without = skeleton_solver::solve_skeleton_stepped(floor_square)});
}

void check_winding_is_passed()
{
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = worker_hole, .weights = {}}}};
    expect_passed({.input = make_holed_square_input({}, skeleton_solver::winding_policy::as_given),
                   .expected = skeleton_solver::solve_skeleton_stepped(
                       worker_square, {.weights = {},
                                       .holes = holes,
                                       .perceptual_floor = std::nullopt,
                                       .noise_floor = std::nullopt,
                                       .winding = skeleton_solver::winding_policy::as_given}),
                   .without = skeleton_solver::solve_skeleton_stepped(worker_square, make_holed_options(holes))});
}

void check_empty_input_is_refused()
{
    expect_refused_as(
        skeleton_solver_demo::solve_stepped(solve_input{}),
        make_expected_refusal(skeleton_solver::refusal_kind::too_few_vertices, skeleton_solver::loop_index{0}));
}
}
