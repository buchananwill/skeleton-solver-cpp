#pragma once

#include <optional>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct listed_case;

enum class case_verdict {
    equal,
    excused,
    differs,
    unknown_mark, // a deviation on no deviation row of the difference register
    holed_mark,   // a deviation on a holed case, which none excuses (holed solver proof decision 21)
    unread,
};

// What a compared case comes to (single-loop proof decision 23).
[[nodiscard]] case_verdict judge_case(std::optional<skeleton_solver_oracle::deviation_name> const& deviation,
                                      std::string_view register_text, std::vector<std::string> const& differences);
// What a listed case comes to: `judge_case`'s verdict, or a failure wherever a holed case carries a deviation.
[[nodiscard]] case_verdict judge_listed_case(listed_case const& listed, std::string_view register_text,
                                             std::vector<std::string> const& differences);
}
