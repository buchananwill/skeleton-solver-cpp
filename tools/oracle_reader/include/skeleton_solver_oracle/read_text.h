#pragma once

#include <skeleton_solver_oracle/read_result.h>
#include <string>

namespace skeleton_solver_oracle
{
[[nodiscard]] read_result<std::string> read_text(std::string const& path);
}
