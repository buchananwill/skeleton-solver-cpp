#include "shown_result.h"

#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <functional>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
std::optional<std::reference_wrapper<skeleton_solver::solve_result const>> find_shown_result(session const& shown)
{
    auto const outcome = get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome->get()))
    {
        return std::nullopt;
    }
    return std::cref(std::get<skeleton_solver::stepped_solve_result>(outcome->get()).result);
}
}
