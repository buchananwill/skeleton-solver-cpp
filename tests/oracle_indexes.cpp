#include "oracle_indexes.h"

#include "read_parsed.h"

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::optional<std::vector<skeleton_solver_oracle::index_entry>> read_committed_case_index()
{
    return read_parsed("index.txt", skeleton_solver_oracle::read_index);
}

std::optional<skeleton_solver_oracle::boundary_index> read_committed_boundary_index()
{
    return read_parsed("boundary/index.txt", skeleton_solver_oracle::read_boundary_index);
}
}
