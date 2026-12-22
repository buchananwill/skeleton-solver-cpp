#pragma once

#include "boundary.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver
{
enum class diagnostic_kind;
struct diagnostic;
struct hole;
}

namespace skeleton_solver_oracle
{
struct boundary_result;
struct case_input;
}

namespace skeleton_solver_tests::detail
{
// The case's input, prepared twice: the two answers are asserted identical, and a prepared one to hold the boundary's
// invariants and the floor it was given.
[[nodiscard]] skeleton_solver::detail::boundary_outcome prepare_case(skeleton_solver_oracle::case_input const& input);
[[nodiscard]] std::vector<skeleton_solver::diagnostic_kind>
list_kinds(std::span<skeleton_solver::diagnostic const> reports);
// The options of an outline with `holes`, which outlive them, and every other setting the default.
[[nodiscard]] skeleton_solver::solve_options make_holed_options(std::span<skeleton_solver::hole const> holes);
// A refusal as a comparison reads it: by kind, loop and no index.
[[nodiscard]] skeleton_solver::input_refusal
make_expected_refusal(skeleton_solver::refusal_kind kind,
                      std::optional<skeleton_solver::loop_index> loop = std::nullopt);

// Each is a test failure where the two differ, numbers by their bits and a refusal by kind, loop and index alone.
void expect_same_refusal(skeleton_solver::input_refusal const& actual, skeleton_solver::input_refusal const& expected);
// The outline predicates of `expected` are not of a preparation, and are not compared.
void expect_same_result(skeleton_solver::detail::prepared_boundary const& actual,
                        skeleton_solver_oracle::boundary_result const& expected);
void expect_same_vertices(std::span<skeleton_solver::vector2 const> actual,
                          std::span<skeleton_solver::vector2 const> expected);
void expect_same_numbers(std::span<double const> actual, std::span<double const> expected);
void expect_same_normalisation(skeleton_solver::normalisation actual, skeleton_solver::normalisation expected);
void expect_same_table(std::span<skeleton_solver::loop const> actual, std::span<skeleton_solver::loop const> expected);
void expect_same_maps(std::span<skeleton_solver::loop_map const> actual,
                      std::span<skeleton_solver::loop_map const> expected);

// The outcome is a refusal, and the expected one.
template <typename Outcome>
void expect_refused_as(Outcome const& outcome, skeleton_solver::input_refusal const& expected)
{
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(outcome));
    expect_same_refusal(std::get<skeleton_solver::input_refusal>(outcome), expected);
}
}
