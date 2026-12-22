#include "finding_lines.h"

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::string join_findings(std::vector<std::string> const& found)
{
    std::string joined;
    for (std::string const& finding : found)
    {
        joined += "\n  " + finding;
    }
    return joined;
}
}
