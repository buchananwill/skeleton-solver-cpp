#pragma once

#include "boundary.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <skeleton_solver_oracle/case_record.h>
#include <span>

namespace skeleton_solver_tests::detail
{
// The case's input, prepared twice: the two answers are asserted identical, and a prepared one to hold the boundary's
// invariants.
[[nodiscard]] skeleton_solver::detail::boundary_outcome prepare_case(skeleton_solver_oracle::case_input const& input);

// Each is a test failure where the two differ, numbers by their bits and a refusal by kind, loop and index alone.
void expect_same_refusal(skeleton_solver::input_refusal const& actual, skeleton_solver::input_refusal const& expected);
void expect_same_vertices(std::span<skeleton_solver::vector2 const> actual,
                          std::span<skeleton_solver::vector2 const> expected);
void expect_same_numbers(std::span<double const> actual, std::span<double const> expected);
void expect_same_normalisation(skeleton_solver::normalisation actual, skeleton_solver::normalisation expected);
void expect_same_table(std::span<skeleton_solver::loop const> actual, std::span<skeleton_solver::loop const> expected);
void expect_same_maps(std::span<skeleton_solver::loop_map const> actual,
                      std::span<skeleton_solver::loop_map const> expected);
}
