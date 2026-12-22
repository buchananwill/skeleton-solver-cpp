#include "interactive_demo_inspection_fixtures.h"
#include "interactive_demo_inspection_rows.h"

#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::diagnostic_place;
using skeleton_solver_demo::refusal_place;
using skeleton_solver_demo::report_line;

// The removals record's report: its outcome and count, then these labels, then its three diagnostics.
[[nodiscard]] std::vector<report_line> make_removals_report(std::vector<report_line> labels);

std::vector<report_row> make_report_rows()
{
    report_line const known_defect_label{.text = "known defect case, shown as recorded", .selects = std::monostate{}};
    return {
        {.name = "solved_with_removals_and_three_diagnostics",
         .shown = inspected_case::removals,
         .expected = make_removals_report({})},
        {.name = "solved_without_removals_has_no_count_line",
         .shown = inspected_case::intact,
         .expected = {{.text = "solved, complete", .selects = std::monostate{}}}},
        {.name = "solved_without_a_map_has_no_count_line",
         .shown = inspected_case::mapless,
         .expected = {{.text = "solved, complete", .selects = std::monostate{}}}},
        {.name = "refusal_selects_the_refusal",
         .shown = inspected_case::refused,
         .expected = {{.text = "refused weight_count, loop 1, edge 2", .selects = refusal_place{}}}},
        {.name = "known_defect_listed_record_is_labelled_under_its_count",
         .shown = inspected_case::removals,
         .listed = skeleton_solver_oracle::case_roster::known_defect,
         .expected = make_removals_report({known_defect_label})},
        {.name = "known_defect_listed_record_restored_by_undo_is_labelled_again",
         .shown = inspected_case::restored,
         .listed = skeleton_solver_oracle::case_roster::known_defect,
         .expected = make_removals_report({known_defect_label})},
        {.name = "clean_listed_record_has_no_label",
         .shown = inspected_case::intact,
         .listed = skeleton_solver_oracle::case_roster::clean,
         .expected = {{.text = "solved, complete", .selects = std::monostate{}}}},
        {.name = "unlisted_record_has_no_label",
         .shown = inspected_case::intact,
         .expected = {{.text = "solved, complete", .selects = std::monostate{}}}},
        {.name = "known_defect_refusal_is_labelled_and_selects_the_refusal",
         .shown = inspected_case::refused,
         .listed = skeleton_solver_oracle::case_roster::known_defect,
         .expected = {{.text = "refused weight_count, loop 1, edge 2", .selects = refusal_place{}},
                      known_defect_label}},
        // Before node 7 an edited case has no outcome, so these rows stop at `not solved` and never reach the label.
        {.name = "known_defect_edited_case_shows_no_record_and_no_label",
         .shown = inspected_case::edited,
         .listed = skeleton_solver_oracle::case_roster::known_defect,
         .expected = {{.text = "not solved", .selects = std::monostate{}}}},
        {.name = "known_defect_roster_on_an_input_with_no_record_has_no_label",
         .shown = inspected_case::unsolved,
         .listed = skeleton_solver_oracle::case_roster::known_defect,
         .expected = {{.text = "not solved", .selects = std::monostate{}}}},
        {.name = "no_outcome_is_not_solved",
         .shown = inspected_case::unsolved,
         .expected = {{.text = "not solved", .selects = std::monostate{}}}},
    };
}

std::vector<report_line> make_removals_report(std::vector<report_line> labels)
{
    std::vector<report_line> lines{{.text = "solved, incomplete", .selects = std::monostate{}},
                                   {.text = "removed vertices 2", .selects = std::monostate{}}};
    lines.insert(lines.end(), labels.begin(), labels.end());
    std::vector<report_line> const diagnostics{
        {.text = "diagnostic 0: winding_normalised, informational", .selects = diagnostic_place{0}},
        {.text = "  outline wound again", .selects = diagnostic_place{0}},
        {.text = "diagnostic 1: step_failure, blocking", .selects = diagnostic_place{1}},
        {.text = "diagnostic 2: causality_violation, offset, edge 6, magnitude 2e+00, informational",
         .selects = diagnostic_place{2}},
        {.text = "  magnitude is in unit space", .selects = diagnostic_place{2}},
        {.text = "  late", .selects = diagnostic_place{2}}};
    lines.insert(lines.end(), diagnostics.begin(), diagnostics.end());
    return lines;
}
}
