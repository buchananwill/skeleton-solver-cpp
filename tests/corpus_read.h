#pragma once

#include <optional>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
// The committed oracle's file, or nothing and a test failure.
[[nodiscard]] std::optional<std::string> read_oracle_file(std::string_view relative);
// Every case the committed index names, or none and a test failure.
[[nodiscard]] std::vector<skeleton_solver_oracle::index_entry> read_committed_index();
}
