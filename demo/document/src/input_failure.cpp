#include "input_failure.h"

#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
std::string_view spell(input_fault fault)
{
    switch (fault)
    {
    case input_fault::unreadable_file:
        return "unreadable_file";
    case input_fault::wrong_format:
        return "wrong_format";
    case input_fault::unexpected_record:
        return "unexpected_record";
    case input_fault::wrong_value_count:
        return "wrong_value_count";
    case input_fault::invalid_value:
        return "invalid_value";
    case input_fault::inconsistent_count:
        return "inconsistent_count";
    case input_fault::missing_end:
        return "missing_end";
    case input_fault::text_after_end:
        return "text_after_end";
    }
    return "unknown";
}

std::string describe_fault_line(int line, std::string_view fault)
{
    std::string message = std::to_string(line) + ": ";
    message += fault;
    return message;
}

source_failure make_source_failure(input_failure failure)
{
    return source_failure{.message = describe_fault_line(failure.line, spell(failure.fault))};
}
}
