#pragma once

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_oracle::detail
{
class record_reader;

// The loop and option records, as they open a case file.
[[nodiscard]] case_input read_case_input(record_reader& reader);
}
