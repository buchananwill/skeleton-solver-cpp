#pragma once

#include "expect_read.h"

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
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
// The committed boundary index, or nothing and a test failure.
[[nodiscard]] std::optional<skeleton_solver_oracle::boundary_index> read_committed_boundary_index();

// What `parse` makes of the oracle's file, or nothing and a test failure.
template <typename Parse>
[[nodiscard]] auto read_parsed(std::string_view relative, Parse parse) -> decltype(expect_read(parse(relative)))
{
    std::optional<std::string> const text = read_oracle_file(relative);
    if (!text)
    {
        return std::nullopt;
    }
    return expect_read(parse(*text));
}
}
