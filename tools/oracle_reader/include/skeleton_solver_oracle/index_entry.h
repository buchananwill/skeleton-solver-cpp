#pragma once

#include <skeleton_solver/strong_value.h>

#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

enum class case_roster { none, clean, known_defect };

using suite_name = strong_value<struct suite_name_tag, std::string>;
using case_name = strong_value<struct case_name_tag, std::string>;
using case_authority = strong_value<struct case_authority_tag, std::string>;
using case_title = strong_value<struct case_title_tag, std::string>;

struct index_entry
{
    suite_name suite;
    case_name name;
    case_authority authority;
    case_roster roster{};
    case_title title;
};

[[nodiscard]] read_result<std::vector<index_entry>> read_index(std::string_view text);
[[nodiscard]] std::string make_case_id(index_entry const& entry);
[[nodiscard]] std::string make_case_path(index_entry const& entry); // relative to tests/oracle
[[nodiscard]] std::string make_trace_path(index_entry const& entry);
}
