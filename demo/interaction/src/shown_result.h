#pragma once

#include <cstddef>
#include <functional>
#include <optional>

namespace skeleton_solver
{
struct solve_result;
struct stepped_solve_result;
}

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
// The shown outcome where it is a solve, or nothing for a refusal and where there is no outcome.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_result const>>
find_shown_stepped(session const& shown);
// The result of that solve.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::solve_result const>>
find_shown_result(session const& shown);
// The snapshot shown, or nothing at the result, which is where a step names no snapshot.
[[nodiscard]] std::optional<std::size_t> find_shown_snapshot(session const& shown);
}
