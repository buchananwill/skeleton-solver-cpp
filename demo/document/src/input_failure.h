#pragma once

#include <skeleton_solver_demo/source_failure.h>
#include <string_view>

namespace skeleton_solver_demo::detail
{
// The faults a case file's input records can have, spelt as the oracle's reader spells them.
enum class input_fault {
    unreadable_file,
    wrong_format,
    unexpected_record,
    wrong_value_count,
    invalid_value,
    inconsistent_count,
    missing_end,
    text_after_end,
};

struct input_failure
{
    input_fault fault{};
    int line{}; // from 1; 0: the file as a whole
};

[[nodiscard]] std::string_view spell(input_fault fault);
[[nodiscard]] source_failure make_source_failure(input_failure failure); // `<line>: <fault>`
}
