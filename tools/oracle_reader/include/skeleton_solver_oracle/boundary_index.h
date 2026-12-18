#pragma once

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/strong_value.h>

#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;

using family_name = strong_value<struct family_name_tag, std::string>;

struct blocking_entry
{
    skeleton_solver::diagnostic_kind kind{};
    bool blocking{};
};

struct corpus_outline_entry
{
    std::string case_id;
    std::vector<outline_predicate> holding;
};

struct boundary_case_entry
{
    family_name family;
    case_name name;
};

struct boundary_index
{
    std::vector<blocking_entry> blocking;
    std::vector<corpus_outline_entry> corpus_outlines;
    std::vector<boundary_case_entry> cases;
};

[[nodiscard]] read_result<boundary_index> read_boundary_index(std::string_view text);
[[nodiscard]] std::string make_boundary_case_path(boundary_case_entry const& entry); // relative to tests/oracle
}
