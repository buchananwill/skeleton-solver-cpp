#pragma once

#include <functional>
#include <optional>

namespace skeleton_solver
{
struct solve_result;
}

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
// The result of the shown outcome, or nothing for a refusal and where there is no outcome.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::solve_result const>>
find_shown_result(session const& shown);
}
