#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <variant>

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

// The shown outcome where it is of this kind, or nothing where it is of another and where there is none.
template <typename Alternative>
[[nodiscard]] std::optional<std::reference_wrapper<Alternative const>> find_shown(session const& shown)
{
    shown_outcome const outcome = get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<Alternative>(outcome->get()))
    {
        return std::nullopt;
    }
    return std::cref(std::get<Alternative>(outcome->get()));
}

// The shown solve and the position in it, or nothing for a refusal and where there is no outcome.
[[nodiscard]] std::optional<shown_solve> find_shown_solve(session const& shown);
[[nodiscard]] skeleton_solver::graph const& get_graph(shown_solve solve);
// The result of the shown solve.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::solve_result const>>
find_shown_result(session const& shown);
}
