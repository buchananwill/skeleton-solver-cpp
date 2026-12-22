#pragma once

#include <skeleton_solver/canonical_polygon.h>

#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <vector>

namespace skeleton_solver_demo
{
struct session;

// What the public types say of the selection, in the shortest round trip; only the input's own facts where no result
// is shown.
[[nodiscard]] std::vector<std::string> compose_inspection(session const& shown);
// The outcome's line, the removed count, the known-defect label where the case was opened from the list under that
// roster and its record is what is shown, and each diagnostic labelled with its detail beneath; or `not solved`.
[[nodiscard]] std::vector<report_line> compose_report(session const& shown, skeleton_solver_oracle::case_roster listed);
// The vertices that the shown result removed from every loop; 0 where no result is shown.
[[nodiscard]] skeleton_solver::removed_vertex_count count_removed_vertices(session const& shown);
}
