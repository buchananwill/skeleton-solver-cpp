#pragma once

#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/strong_value.h"
#include "step_failure.h"

#include <span>
#include <vector>

// solve-entry.ts summarise and its push helpers.
namespace skeleton_solver
{
struct graph;

namespace detail
{
using boundary_reports = strong_value<struct boundary_reports_tag, std::vector<diagnostic>>;
using solver_reports = strong_value<struct solver_reports_tag, std::vector<diagnostic>>;
using causality_reports = strong_value<struct causality_reports_tag, std::vector<diagnostic>>;
using holed_reports = strong_value<struct holed_reports_tag, std::vector<diagnostic>>;

struct solve_reports
{
    boundary_reports boundary;
    std::vector<step_failure_kind> failures; // every step's, in order
    solver_reports solver;
    causality_reports causality;
    holed_reports holed;
};

// The result's diagnostics in their order: `unresolved_edges` where an interior edge has no target, and the holed
// findings last, only on a solve that would otherwise be complete.
[[nodiscard]] std::vector<diagnostic> gather_diagnostics(solve_reports reports, graph const& solved);
[[nodiscard]] bool is_complete(std::span<diagnostic const> gathered, graph const& solved);
}
}
