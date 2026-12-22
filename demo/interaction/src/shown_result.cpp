#include "shown_result.h"

#include "find_shown.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo::detail
{
std::optional<shown_solve> find_shown_solve(session const& shown)
{
    std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_result const>> const stepped =
        find_shown<skeleton_solver::stepped_solve_result>(shown);
    if (!stepped)
    {
        return std::nullopt;
    }
    bool const is_snapshot = shown.step && shown.step->value < stepped->get().snapshots.size();
    return shown_solve{.stepped = *stepped,
                       .snapshot = is_snapshot ? std::optional<std::size_t>{shown.step->value} : std::nullopt};
}

std::optional<shown_solve> find_current_solve(session const& shown)
{
    if (is_solving(shown))
    {
        return std::nullopt;
    }
    return find_shown_solve(shown);
}

skeleton_solver::graph const& get_graph(shown_solve solve)
{
    skeleton_solver::stepped_solve_result const& stepped = solve.stepped.get();
    return solve.snapshot ? stepped.snapshots[*solve.snapshot] : stepped.result.graph;
}

std::optional<std::reference_wrapper<skeleton_solver::solve_result const>> find_current_result(session const& shown)
{
    std::optional<shown_solve> const solve = find_current_solve(shown);
    if (!solve)
    {
        return std::nullopt;
    }
    return std::cref(solve->stepped.get().result);
}
}
