#pragma once

#include <skeleton_solver/vector2.h>

#include <string_view>
#include <vector>

// The rows of the suite skeleton.geometry, one function for each feature's rows file.
namespace skeleton_solver_tests::detail
{
using ring_points = std::vector<skeleton_solver::vector2>;

inline constexpr std::string_view check_row_prefix = "skeleton.geometry.stages.checks.";
inline constexpr std::string_view environment_row_prefix = "skeleton.geometry.stages.environment.";

void add_check_rows();
void add_shape_rows();
void add_loop_rows();
void add_environment_rows();
void add_direction_angle_rows();
void add_measure_rows();
void add_clip_rows();
void add_union_rows();
}
