#include "scratch_directory.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>
#include <system_error>

namespace skeleton_solver_tests::detail
{
scratch_directory::scratch_directory(std::string const& row)
{
    constexpr int attempts = 1000;
    std::error_code error;
    std::filesystem::path const parent = std::filesystem::temp_directory_path(error);
    if (error)
    {
        ADD_FAILURE() << "no temporary directory: " << error.message();
        return;
    }
    for (int attempt = 0; attempt < attempts; ++attempt)
    {
        std::filesystem::path const candidate =
            parent / ("skeleton_solver_scratch_" + row + "_" + std::to_string(attempt));
        // Making the directory is what takes its name: it reports false where the name was taken.
        if (std::filesystem::create_directory(candidate, error))
        {
            path = candidate;
            return;
        }
        if (error)
        {
            ADD_FAILURE() << candidate.string() << ": " << error.message();
            return;
        }
    }
    ADD_FAILURE() << "every name of a scratch directory for " << row << " was taken";
}

scratch_directory::~scratch_directory()
{
    if (!path.empty())
    {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
}
}
