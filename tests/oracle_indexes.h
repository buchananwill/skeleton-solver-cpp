#pragma once

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <vector>

// The committed oracle's indexes, which more than one suite reads; each is nothing and a test failure where unreadable.
namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::optional<std::vector<skeleton_solver_oracle::index_entry>> read_committed_case_index();
[[nodiscard]] std::optional<skeleton_solver_oracle::boundary_index> read_committed_boundary_index();
}
