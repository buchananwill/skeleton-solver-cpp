#pragma once

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

using solve_family_name = strong_value<struct solve_family_name_tag, std::string>;
using deviation_name = strong_value<struct deviation_name_tag, std::string>; // "diff_67"

struct solve_case_entry
{
    solve_family_name family;
    case_name name;
    std::optional<deviation_name> deviation;
};

[[nodiscard]] read_result<std::vector<solve_case_entry>> read_solve_index(std::string_view text);
[[nodiscard]] std::string make_solve_case_path(solve_case_entry const& entry); // relative to tests/oracle
[[nodiscard]] std::string make_solve_trace_path(solve_case_entry const& entry);
}
