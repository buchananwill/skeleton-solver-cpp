#include "index_lookup.h"
#include "number_text.h"
#include "spellings.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <skeleton_solver_demo/report_lines.h>
#include <string>
#include <variant>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::string make_solved_line(skeleton_solver::stepped_solve_result const& stepped);
[[nodiscard]] std::string make_refused_line(skeleton_solver::input_refusal const& refusal);
}

namespace skeleton_solver_demo
{
std::string make_outcome_line(skeleton_solver::stepped_solve_outcome const& outcome)
{
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome))
    {
        return detail::make_refused_line(std::get<skeleton_solver::input_refusal>(outcome));
    }
    return detail::make_solved_line(std::get<skeleton_solver::stepped_solve_result>(outcome));
}

std::string make_diagnostic_line(std::size_t place, skeleton_solver::diagnostic const& reported)
{
    std::string line = "diagnostic ";
    line += detail::make_integer_text(place);
    line += ": ";
    line += detail::spell(reported.kind);
    if (reported.causality)
    {
        skeleton_solver::causality_detail const& causality = *reported.causality;
        bool const names_node = std::holds_alternative<skeleton_solver::node_id>(causality.element_id);
        line += ", ";
        line += detail::spell(causality.oracle);
        line += names_node ? ", node " : ", edge ";
        line += detail::make_integer_text(detail::get_value(causality.element_id));
        line += ", magnitude ";
        line += detail::make_magnitude_text(causality.magnitude);
    }
    return line;
}
}

namespace skeleton_solver_demo::detail
{
std::string make_solved_line(skeleton_solver::stepped_solve_result const& stepped)
{
    std::string line = stepped.result.complete ? "solved, complete" : "solved, incomplete";
    if (stepped.first_failed_snapshot)
    {
        line += ", first failed step ";
        line += make_integer_text(*stepped.first_failed_snapshot);
    }
    return line;
}

std::string make_refused_line(skeleton_solver::input_refusal const& refusal)
{
    std::string line = "refused ";
    line += spell(refusal.kind);
    if (refusal.loop)
    {
        line += ", loop ";
        line += make_integer_text(refusal.loop->value);
    }
    if (refusal.index)
    {
        bool const names_vertex = std::holds_alternative<skeleton_solver::input_vertex_index>(*refusal.index);
        line += names_vertex ? ", vertex " : ", edge ";
        line += make_integer_text(get_value(*refusal.index));
    }
    return line;
}
}
