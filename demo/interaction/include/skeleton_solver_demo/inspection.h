#pragma once

#include <skeleton_solver/canonical_polygon.h>

#include <skeleton_solver_demo/report_line.h>
#include <string>
#include <vector>

namespace skeleton_solver_oracle
{
enum class case_roster;
}

namespace skeleton_solver_demo
{
struct session;

// What the public types say of the selection, in the shortest round trip; only the input's own facts where no result
// is shown, as while solving.
[[nodiscard]] std::vector<std::string> compose_inspection(session const& shown);
// The outcome's line, the removed count, the known-defect label where the shown result is the opened case's record and
// `listed` is `known_defect`, each diagnostic labelled with its detail beneath, and each difference from the record; or
// `solving` alone while solving. The window passes the roster of the list entry that the session's opened case came
// from, and `none` for a session not opened from the list; the session holds no roster to check it against.
[[nodiscard]] std::vector<report_line> compose_report(session const& shown, skeleton_solver_oracle::case_roster listed);
// The vertices that the shown result removed from every loop; 0 where no result is shown, as while solving.
[[nodiscard]] skeleton_solver::removed_vertex_count count_removed_vertices(session const& shown);
}
