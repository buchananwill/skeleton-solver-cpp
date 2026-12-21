#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace skeleton_solver_demo
{
// The shortest text that reads back to the same bits, and `nan`, `inf` or `-inf`.
[[nodiscard]] std::string format_number(double value);
// Nothing unless the whole text is a number as a case file spells one; `-0` is taken and its sign kept.
[[nodiscard]] std::optional<double> parse_number(std::string_view text);
}
