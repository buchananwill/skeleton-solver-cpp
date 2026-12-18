#pragma once

#include <skeleton_solver/strong_value.h>

#include <skeleton_solver_oracle/numeric_names.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

using input_tokens = strong_value<struct input_tokens_tag, std::vector<std::string>>;
using result_tokens = strong_value<struct result_tokens_tag, std::vector<std::string>>;

struct numeric_vector
{
    input_tokens inputs;
    result_tokens results;
};

struct numeric_group
{
    primitive_name primitive;
    group_name group;
    std::vector<numeric_vector> vectors;
};

[[nodiscard]] read_result<numeric_group> read_numeric_group(std::string_view text);
}
