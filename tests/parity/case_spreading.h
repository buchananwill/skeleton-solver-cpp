#pragma once

#include <optional>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct listed_case;

// A case's differences from upstream, or the fault that stopped the read of its record or trace.
using case_finding = skeleton_solver_oracle::read_result<std::vector<std::string>>;

// What each case comes to, at the case's index, found across the hardware threads with every worker joined and nothing
// reported, so that the caller reports in case order (SSC.D651); a slot that no worker filled is empty.
[[nodiscard]] std::vector<std::optional<case_finding>> find_spread_findings(std::vector<listed_case> const& cases);
}
