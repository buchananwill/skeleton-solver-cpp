#pragma once

#include <filesystem>
#include <string>

namespace skeleton_solver_tests::detail
{
// A directory made for one row and removed with it; its name is taken with the directory, so that no other run of the
// same row can share it. Defined in interactive_demo_saving_tests.cpp.
struct scratch_directory
{
    std::filesystem::path path; // empty where no directory could be made

    explicit scratch_directory(std::string const& row);
    scratch_directory(scratch_directory const&) = delete;
    scratch_directory& operator=(scratch_directory const&) = delete;
    ~scratch_directory();
};
}
