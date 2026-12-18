#pragma once

#include <string_view>

namespace skeleton_solver_oracle
{
enum class read_fault {
    unreadable_file,
    wrong_format,
    unexpected_record,
    wrong_value_count,
    invalid_value,
    out_of_range,
    inconsistent_count,
    missing_end,
    text_after_end,
};

[[nodiscard]] std::string_view spell(read_fault fault);
}
