#pragma once

#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
// Each finding on a line of its own, for a failure message.
[[nodiscard]] std::string join_findings(std::vector<std::string> const& found);
// A test failure naming `what` and every finding, where there is one.
void expect_no_findings(std::vector<std::string> const& found, std::string_view what);
void append_findings(std::vector<std::string>& found, std::vector<std::string> more);
// An edge as upstream spells it, `e5`.
[[nodiscard]] std::string spell_edge(skeleton_solver::edge_id id);
// A link slot as upstream spells it: an edge, a birth token as `t0`, or `none`.
[[nodiscard]] std::string spell_link(std::optional<skeleton_solver::detail::wavefront_member> held);
}
