#pragma once

#include <string_view>

// The rows of the suite skeleton.geometry, one function for each feature's rows file.
namespace skeleton_solver_tests::detail
{
inline constexpr std::string_view check_row_prefix = "skeleton.geometry.stages.checks.";
inline constexpr std::string_view environment_row_prefix = "skeleton.geometry.stages.environment.";

void add_check_rows();
void add_shape_rows();
void add_loop_rows();
void add_environment_rows();
void add_direction_angle_rows();
void add_measure_rows();
void add_node_time_rows();
void add_malformed_rows();
}
