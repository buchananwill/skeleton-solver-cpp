#pragma once

#include <skeleton_solver/geometry_error.h>

#include <optional>

// The rows of the suite skeleton.geometry, one function for each feature's rows file.
namespace skeleton_solver_tests::detail
{
void add_check_rows();
void add_environment_rows();
void add_direction_angle_rows();

// Fails the row unless the result is an error of the kind expected, with that kind's sentence, or no error where none
// is expected.
void expect_geometry_outcome(std::optional<skeleton_solver::geometry_error> const& actual,
                             std::optional<skeleton_solver::geometry_error_kind> expected);
}
