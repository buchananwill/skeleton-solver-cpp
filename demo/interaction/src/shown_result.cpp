#include "shown_result.h"

#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_result const>>
find_shown_stepped(session const& shown)
{
    auto const outcome = get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome->get()))
    {
        return std::nullopt;
    }
    return std::cref(std::get<skeleton_solver::stepped_solve_result>(outcome->get()));
}

std::optional<std::reference_wrapper<skeleton_solver::solve_result const>> find_shown_result(session const& shown)
{
    auto const stepped = find_shown_stepped(shown);
    if (!stepped)
    {
        return std::nullopt;
    }
    return std::cref(stepped->get().result);
}

std::optional<std::size_t> find_shown_snapshot(session const& shown)
{
    auto const stepped = find_shown_stepped(shown);
    bool const is_snapshot = stepped && shown.step && shown.step->value < stepped->get().snapshots.size();
    return is_snapshot ? std::optional<std::size_t>{shown.step->value} : std::nullopt;
}
}
