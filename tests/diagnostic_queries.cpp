#include "diagnostic_queries.h"

#include <skeleton_solver/diagnostic.h>

#include <algorithm>
#include <vector>

namespace skeleton_solver_tests::detail
{
bool has_diagnostic(std::vector<skeleton_solver::diagnostic> const& reports, skeleton_solver::diagnostic_kind kind)
{
    return std::ranges::find(reports, kind, &skeleton_solver::diagnostic::kind) != reports.end();
}
}
