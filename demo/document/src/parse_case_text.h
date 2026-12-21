#pragma once

#include "input_failure.h"

#include <skeleton_solver_demo/input_file.h>
#include <string_view>
#include <variant>

namespace skeleton_solver_demo::detail
{
// What parse_case reads, with the failure kept as the fault and its line.
[[nodiscard]] std::variant<parsed_case, input_failure> parse_case_text(std::string_view text);
}
