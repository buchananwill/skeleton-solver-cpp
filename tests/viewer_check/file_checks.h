#pragma once

#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>

namespace skeleton_solver_tests::detail
{
// The first failed expectation of what new, open and save leave in the window. `case_file` is a committed case with a
// record, and the saved file is written beside `png_file`.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_failed_file_row(std::string const& case_file,
                                                                                       std::string const& png_file);
}
