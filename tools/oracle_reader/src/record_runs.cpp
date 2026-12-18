#include "record_runs.h"

#include "record_reader.h"

#include <skeleton_solver_oracle/read_fault.h>
#include <string>
#include <string_view>

namespace skeleton_solver_oracle::detail
{
std::string read_path_word(record_reader& reader)
{
    std::string_view const word = reader.read_word();
    if (word.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string_view::npos)
    {
        reader.fail(read_fault::invalid_value);
    }
    return std::string{word};
}
}
