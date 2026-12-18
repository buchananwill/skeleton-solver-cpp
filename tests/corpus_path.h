#pragma once

#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
// A path beneath the committed oracle, whose directory the build defines.
[[nodiscard]] inline std::string make_corpus_path(std::string_view relative)
{
    std::string path{SKELETON_SOLVER_ORACLE_DIRECTORY};
    path.append("/").append(relative);
    return path;
}
}
