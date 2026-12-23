#pragma once

#include <string>
#include <vector>

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
// Empty unless the current outcome is of an unedited opened case (demo 12).
[[nodiscard]] std::vector<std::string> find_record_differences(session const& shown);
}
