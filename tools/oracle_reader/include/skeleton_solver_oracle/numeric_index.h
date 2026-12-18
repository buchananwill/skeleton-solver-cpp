#pragma once

#include <skeleton_solver/strong_value.h>

#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

using primitive_name = strong_value<struct primitive_name_tag, std::string>;
using group_name = strong_value<struct group_name_tag, std::string>;

// A `file` line of tests/oracle/numeric/index.txt.
struct numeric_index_entry
{
    primitive_name primitive;
    group_name group;
    int count{};
};

[[nodiscard]] read_result<std::vector<numeric_index_entry>> read_numeric_index(std::string_view text);
}
