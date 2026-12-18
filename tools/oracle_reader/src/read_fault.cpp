#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>

namespace skeleton_solver_oracle
{
std::string_view spell(read_fault fault)
{
    switch (fault)
    {
    case read_fault::unreadable_file:
        return "unreadable_file";
    case read_fault::wrong_format:
        return "wrong_format";
    case read_fault::unexpected_record:
        return "unexpected_record";
    case read_fault::wrong_value_count:
        return "wrong_value_count";
    case read_fault::invalid_value:
        return "invalid_value";
    case read_fault::out_of_range:
        return "out_of_range";
    case read_fault::inconsistent_count:
        return "inconsistent_count";
    case read_fault::missing_end:
        return "missing_end";
    case read_fault::text_after_end:
        return "text_after_end";
    }
    return "unknown";
}
}
