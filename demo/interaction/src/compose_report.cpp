#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_demo/report_lines.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
void append_removed_line(session const& shown, std::vector<report_line>& lines);
void append_diagnostic_lines(std::vector<skeleton_solver::diagnostic> const& diagnostics,
                             std::vector<report_line>& lines);
void append_known_defect_line(session const& shown, skeleton_solver_oracle::case_roster listed,
                              std::vector<report_line>& lines);

void append_removed_line(session const& shown, std::vector<report_line>& lines)
{
    int const removed = count_removed_vertices(shown).value;
    if (removed > 0)
    {
        lines.push_back({.text = "removed vertices " + std::to_string(removed), .selects = std::monostate{}});
    }
}

void append_known_defect_line(session const& shown, skeleton_solver_oracle::case_roster listed,
                              std::vector<report_line>& lines)
{
    bool const is_record_shown = shown.opened.has_value() && shown.origin == shown_origin::recorded;
    if (listed == skeleton_solver_oracle::case_roster::known_defect && is_record_shown)
    {
        lines.push_back({.text = "known defect case, shown as recorded", .selects = std::monostate{}});
    }
}

void append_diagnostic_lines(std::vector<skeleton_solver::diagnostic> const& diagnostics,
                             std::vector<report_line>& lines)
{
    for (std::size_t place = 0; place < diagnostics.size(); ++place)
    {
        skeleton_solver::diagnostic const& reported = diagnostics[place];
        report_target const pressed = diagnostic_place{place};
        std::string const label = skeleton_solver::is_blocking(reported.kind) ? ", blocking" : ", informational";
        lines.push_back({.text = make_diagnostic_line(place, reported) + label, .selects = pressed});
        if (reported.causality)
        {
            lines.push_back({.text = "  magnitude is in unit space", .selects = pressed});
        }
        if (!reported.detail.empty())
        {
            lines.push_back({.text = "  " + reported.detail, .selects = pressed});
        }
    }
}
}

std::vector<report_line> compose_report(session const& shown, skeleton_solver_oracle::case_roster listed)
{
    auto const outcome = get_shown_outcome(shown);
    if (!outcome)
    {
        return {report_line{.text = "not solved", .selects = std::monostate{}}};
    }
    skeleton_solver::stepped_solve_outcome const& reported = outcome->get();
    bool const is_refusal = std::holds_alternative<skeleton_solver::input_refusal>(reported);
    report_target const outcome_press = is_refusal ? report_target{refusal_place{}} : report_target{std::monostate{}};
    std::vector<report_line> lines{report_line{.text = make_outcome_line(reported), .selects = outcome_press}};
    if (!is_refusal)
    {
        detail::append_removed_line(shown, lines);
    }
    detail::append_known_defect_line(shown, listed, lines);
    if (!is_refusal)
    {
        detail::append_diagnostic_lines(std::get<skeleton_solver::stepped_solve_result>(reported).result.diagnostics,
                                        lines);
    }
    return lines;
}
}
