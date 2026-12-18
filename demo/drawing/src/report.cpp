#include "report.h"

#include "number_text.h"
#include "spellings.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/scene.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::string make_outcome_line(skeleton_solver::stepped_solve_outcome const& outcome);
[[nodiscard]] std::string make_solved_line(skeleton_solver::stepped_solve_result const& stepped);
[[nodiscard]] std::string make_refused_line(skeleton_solver::input_refusal const& refusal);
[[nodiscard]] std::string make_diagnostic_line(std::size_t place, skeleton_solver::diagnostic const& diagnostic);

std::vector<std::string> compose_report(scene const& drawn, std::optional<panel_view> const& view)
{
    std::vector<std::string> lines{make_outcome_line(drawn.outcome)};
    if (!view)
    {
        lines.emplace_back("no drawable extent");
    }
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(drawn.outcome))
    {
        std::vector<skeleton_solver::diagnostic> const& diagnostics =
            std::get<skeleton_solver::stepped_solve_result>(drawn.outcome).result.diagnostics;
        for (std::size_t place = 0; place < diagnostics.size(); ++place)
        {
            lines.push_back(make_diagnostic_line(place, diagnostics[place]));
        }
    }
    return lines;
}

std::string make_outcome_line(skeleton_solver::stepped_solve_outcome const& outcome)
{
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome))
    {
        return make_refused_line(std::get<skeleton_solver::input_refusal>(outcome));
    }
    return make_solved_line(std::get<skeleton_solver::stepped_solve_result>(outcome));
}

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
        line += make_integer_text(std::visit([](auto const& index) { return index.value; }, *refusal.index));
    }
    return line;
}

std::string make_diagnostic_line(std::size_t place, skeleton_solver::diagnostic const& diagnostic)
{
    std::string line = "diagnostic ";
    line += make_integer_text(place);
    line += ": ";
    line += spell(diagnostic.kind);
    if (diagnostic.causality)
    {
        skeleton_solver::causality_detail const& causality = *diagnostic.causality;
        bool const names_node = std::holds_alternative<skeleton_solver::node_id>(causality.element_id);
        line += ", ";
        line += spell(causality.oracle);
        line += names_node ? ", node " : ", edge ";
        line += make_integer_text(std::visit([](auto const& id) { return id.value; }, causality.element_id));
        line += ", magnitude ";
        line += make_magnitude_text(causality.magnitude);
    }
    return line;
}
}
