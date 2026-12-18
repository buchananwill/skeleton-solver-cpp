#include "read_parsed.h"

#include "corpus_path.h"
#include "expect_read.h"

#include <optional>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
std::optional<std::string> read_oracle_file(std::string_view relative)
{
    return expect_read(skeleton_solver_oracle::read_text(make_corpus_path(relative)));
}
}
