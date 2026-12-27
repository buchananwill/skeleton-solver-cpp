#include "corpus_read.h"

#include "corpus_path.h"
#include "expect_read.h"

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
skeleton_solver_oracle::read_result<std::string> read_oracle_text(std::string_view relative)
{
    return skeleton_solver_oracle::read_text(make_corpus_path(relative));
}

std::optional<std::string> read_oracle_file(std::string_view relative)
{
    return expect_read(read_oracle_text(relative));
}

std::vector<skeleton_solver_oracle::index_entry> read_committed_index()
{
    std::optional<std::vector<skeleton_solver_oracle::index_entry>> entries =
        read_parsed("index.txt", skeleton_solver_oracle::read_index);
    return std::move(entries).value_or(std::vector<skeleton_solver_oracle::index_entry>{});
}

std::optional<skeleton_solver_oracle::boundary_index> read_committed_boundary_index()
{
    return read_parsed("boundary/index.txt", skeleton_solver_oracle::read_boundary_index);
}
}
