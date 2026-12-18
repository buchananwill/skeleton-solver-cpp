#pragma once

#include "expect_read.h"

#include <optional>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
// The text of a file of the oracle corpus, or nothing and a test failure.
[[nodiscard]] std::optional<std::string> read_oracle_file(std::string_view relative);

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
