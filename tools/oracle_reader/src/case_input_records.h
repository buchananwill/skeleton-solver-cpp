#pragma once

#include "record_reader.h"

#include <skeleton_solver_oracle/case_record.h>

namespace skeleton_solver_oracle::detail
{
// The loop and option records, as they open a case file.
[[nodiscard]] case_input read_case_input(record_reader& reader);
}
