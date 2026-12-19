#include "report.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/report_lines.h>
#include <skeleton_solver_demo/scene.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
std::vector<std::string> compose_report(scene const& drawn, std::optional<panel_view> view)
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
}
