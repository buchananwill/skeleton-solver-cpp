#pragma once

#include <skeleton_solver/strong_value.h>

#include <string>
#include <string_view>

namespace skeleton_solver_oracle::detail
{
using path_directory = skeleton_solver::strong_value<struct path_directory_tag, std::string_view>;
using case_group = skeleton_solver::strong_value<struct case_group_tag, std::string_view>; // a suite or a family
using case_leaf = skeleton_solver::strong_value<struct case_leaf_tag, std::string_view>;
using path_extension = skeleton_solver::strong_value<struct path_extension_tag, std::string_view>;

[[nodiscard]] std::string join_case_id(case_group group, case_leaf name);
[[nodiscard]] std::string join_case_path(path_directory directory, case_group group, case_leaf name,
                                         path_extension extension);
}
