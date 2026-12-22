#include "inspection_lines.h"

#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <functional>
#include <optional>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/session.h>
#include <string>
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

std::optional<std::reference_wrapper<skeleton_solver::loop_map const>> find_shown_loop_map(session const& shown,
                                                                                           loop_place place)
{
    auto const result = find_shown_result(shown);
    if (!result || place.value >= result->get().loop_maps.size())
    {
        return std::nullopt;
    }
    return std::cref(result->get().loop_maps[place.value]);
}

std::string make_point_text(skeleton_solver::vector2 point)
{
    return "(" + format_number(point.x) + ", " + format_number(point.y) + ")";
}
}
