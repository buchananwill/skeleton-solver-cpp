#pragma once

#include "planted_text.h"

#include <skeleton_solver_oracle/read_fault.h>
#include <span>
#include <string_view>

namespace skeleton_solver_tests::detail
{
// The reader and the hand-written sample that a planted fault is made in.
enum class planted_file {
    solved_case,
    refused_case,
    index,
    trace,
    numbers,
    prepared_boundary,
    boundary_index,
    numeric_index,
    numeric_group,
    solve_index
};

struct planted_fault
{
    std::string_view name;
    planted_file file{};
    replaced_lines from;
    replacing_text to;
    skeleton_solver_oracle::read_fault fault{};
    int line{};
};

// One test for each row, named `<suite>.<name of the row>`.
void add_fault_rows(std::string_view suite, std::span<planted_fault const> rows);
}
