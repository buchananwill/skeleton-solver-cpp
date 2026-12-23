#pragma once

#include <optional>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
enum class case_verdict {
    equal,
    excused,
    differs,
    unknown_mark, // a deviation on no deviation row of the difference register
    unread,
    awaiting, // holed, which node 8 solves
};

// What a compared case comes to (single-loop proof decision 23).
[[nodiscard]] case_verdict judge_case(std::optional<skeleton_solver_oracle::deviation_name> const& deviation,
                                      std::string_view register_text, std::vector<std::string> const& differences);
}
