#include "shown_result.h"

#include "find_shown.h"

#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <functional>
#include <optional>

namespace skeleton_solver_demo::detail
{
std::optional<std::reference_wrapper<skeleton_solver::solve_result const>> find_shown_result(session const& shown)
{
    auto const stepped = find_shown<skeleton_solver::stepped_solve_result>(shown);
    if (!stepped)
    {
        return std::nullopt;
    }
    return std::cref(stepped->get().result);
}
}
