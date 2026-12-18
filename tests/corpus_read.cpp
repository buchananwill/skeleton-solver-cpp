#include "corpus_read.h"

#include "corpus_path.h"
#include "expect_read.h"

#include <optional>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::optional<std::string> read_oracle_file(std::string_view relative)
{
    return expect_read(skeleton_solver_oracle::read_text(make_corpus_path(relative)));
}

std::vector<skeleton_solver_oracle::index_entry> read_committed_index()
{
    std::optional<std::string> const text = read_oracle_file("index.txt");
    if (!text)
    {
        return {};
    }
    std::optional<std::vector<skeleton_solver_oracle::index_entry>> entries =
        expect_read(skeleton_solver_oracle::read_index(*text));
    return std::move(entries).value_or(std::vector<skeleton_solver_oracle::index_entry>{});
}
}
