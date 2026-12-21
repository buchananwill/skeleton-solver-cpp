#pragma once

#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
// The committed oracle's directory, which the build defines.
[[nodiscard]] inline std::string make_oracle_directory()
{
    return SKELETON_SOLVER_ORACLE_DIRECTORY;
}

// A path beneath the committed oracle.
[[nodiscard]] inline std::string make_corpus_path(std::string_view relative)
{
    std::string path = make_oracle_directory();
    path.append("/").append(relative);
    return path;
}
}
