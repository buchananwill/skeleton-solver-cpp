#pragma once

#include <skeleton_solver/strong_value.h>

#include <string>
#include <string_view>

namespace skeleton_solver_demo
{
using file_path = skeleton_solver::strong_value<struct file_path_tag, std::string>;

// Writes the text over the file, and says whether all of it was written.
[[nodiscard]] bool did_write_text(file_path const& path, std::string_view text);
}
