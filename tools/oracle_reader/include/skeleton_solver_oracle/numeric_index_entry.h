#pragma once

#include <skeleton_solver_oracle/numeric_names.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
// A `file` line of tests/oracle/numeric/index.txt.
struct numeric_index_entry
{
    primitive_name primitive;
    group_name group;
    int count{};
};

[[nodiscard]] read_result<std::vector<numeric_index_entry>> read_numeric_index(std::string_view text);
[[nodiscard]] std::string make_numeric_id(numeric_index_entry const& entry);   // `<primitive>.<group>`
[[nodiscard]] std::string make_numeric_path(numeric_index_entry const& entry); // relative to tests/oracle
}
