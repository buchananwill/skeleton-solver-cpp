#pragma once

#include "expect_read.h"

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
// The committed oracle's file, or the fault that stopped its read; no test failure, so a worker thread may call it.
[[nodiscard]] skeleton_solver_oracle::read_result<std::string> read_oracle_text(std::string_view relative);
// The committed oracle's file, or nothing and a test failure.
[[nodiscard]] std::optional<std::string> read_oracle_file(std::string_view relative);
// Every case the committed index names, or none and a test failure.
[[nodiscard]] std::vector<skeleton_solver_oracle::index_entry> read_committed_index();
// The committed boundary index, or nothing and a test failure.
[[nodiscard]] std::optional<skeleton_solver_oracle::boundary_index> read_committed_boundary_index();

// What `parse` makes of the oracle's file, or the fault that stopped the read; no test failure.
template <typename Parse>
[[nodiscard]] auto read_parsed_result(std::string_view relative, Parse parse) -> decltype(parse(relative))
{
    skeleton_solver_oracle::read_result<std::string> const text = read_oracle_text(relative);
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(text))
    {
        return std::get<skeleton_solver_oracle::read_failure>(text);
    }
    return parse(std::get<std::string>(text));
}

// What `parse` makes of the oracle's file, or nothing and a test failure.
template <typename Parse>
[[nodiscard]] auto read_parsed(std::string_view relative, Parse parse) -> decltype(expect_read(parse(relative)))
{
    return expect_read(read_parsed_result(relative, parse));
}
}
