#pragma once

#include <skeleton_solver_oracle/outline_predicate.h>
#include <vector>

namespace skeleton_solver_oracle::detail
{
class record_reader;

// A count, and that many outline predicates.
[[nodiscard]] std::vector<outline_predicate> read_outline_predicates(record_reader& reader);
}
