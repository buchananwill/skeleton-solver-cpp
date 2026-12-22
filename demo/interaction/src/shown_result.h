#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver
{
struct graph;
struct solve_result;
struct stepped_solve_result;
}

namespace skeleton_solver_demo::detail
{
struct shown_solve
{
    std::reference_wrapper<skeleton_solver::stepped_solve_result const> stepped;
    std::optional<std::size_t> snapshot; // empty at the result
};

// The shown solve and the position in it, or nothing for a refusal and where there is no outcome; while solving it is
// an earlier input's.
[[nodiscard]] std::optional<shown_solve> find_shown_solve(session const& shown);
// The same, or nothing while solving.
[[nodiscard]] std::optional<shown_solve> find_current_solve(session const& shown);
[[nodiscard]] skeleton_solver::graph const& get_graph(shown_solve solve);
// The graph at the position in the current solve.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::graph const>>
find_current_graph(session const& shown);
// The result of the current solve.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::solve_result const>>
find_current_result(session const& shown);
}
