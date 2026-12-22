#pragma once

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
// Each finding on a line of its own, for a failure message.
[[nodiscard]] std::string join_findings(std::vector<std::string> const& found);
}
