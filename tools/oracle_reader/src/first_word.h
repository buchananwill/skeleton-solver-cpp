#pragma once

#include <string_view>

namespace skeleton_solver_oracle::detail
{
// A record's kind: what precedes its first space.
[[nodiscard]] std::string_view get_first_word(std::string_view text);
}
