#pragma once

#include <cstddef>
#include <string_view>

namespace skeleton_solver_oracle::detail
{
// Removes the decimal digits at the front of `text` and counts them.
[[nodiscard]] std::size_t consume_digits(std::string_view& text);
}
