#pragma once

#include "input_failure.h"
#include "numbered_line.h"

#include <skeleton_solver_demo/input_file.h>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
// The records that open a case, from after its first line to its `end` or its `outcome`.
struct case_body
{
    std::vector<numbered_line> records;
    case_ending ending{};
};

// A copy of the oracle reader's read_records in text_record.cpp, as this library links core alone, which gives the
// failure where the text does not reach `end` or `outcome`, or has text after `end`.
[[nodiscard]] std::variant<case_body, input_failure> find_case_body(std::string_view text);
}
