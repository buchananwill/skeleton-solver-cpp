#pragma once

#include "interactive_demo_inspection_fixtures.h"

#include <optional>
#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct inspection_row
{
    std::string name;
    inspected_case shown;
    std::optional<skeleton_solver_demo::snapshot_index> step; // nothing: the result
    skeleton_solver_demo::selection chosen;
    std::vector<std::string> expected;
};

struct report_row
{
    std::string name;
    inspected_case shown;
    skeleton_solver_oracle::case_roster listed{}; // none: not opened from the list
    std::vector<skeleton_solver_demo::report_line> expected;
};

[[nodiscard]] std::vector<inspection_row> make_input_selection_rows();
[[nodiscard]] std::vector<inspection_row> make_graph_selection_rows();
[[nodiscard]] std::vector<report_row> make_report_rows();
void add_numbering_rows();
}
