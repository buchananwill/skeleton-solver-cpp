#include "fp_guard.h"

#include "solve_summary.h"

#include "diagnostic_construction.h"
#include "edge_queries.h"
#include "holed_guard.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/diagnostic_blocking.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "step_failure.h"

#include <algorithm>
#include <iterator>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
inline constexpr std::string_view unresolved_edges_sentence =
    "At least one interior edge finished without a target node.";

[[nodiscard]] bool has_unresolved_edge(graph const& solved);

holed_reports find_holed_reports(graph const& solved, perceptual_floor_length floor)
{
    return solved.loops.size() > 1 ? holed_reports{find_holed_violations(solved, floor)} : holed_reports{};
}

std::vector<diagnostic> gather_diagnostics(solve_reports reports, graph const& solved)
{
    std::vector<diagnostic> gathered = std::move(reports.boundary.value);
    std::ranges::transform(reports.failures, std::back_inserter(gathered), [](step_failure_kind failure) {
        return make_diagnostic(diagnostic_kind::step_failure, describe_step_failure(failure));
    });
    std::ranges::move(reports.solver.value, std::back_inserter(gathered));
    std::ranges::move(reports.causality.value, std::back_inserter(gathered));
    if (has_unresolved_edge(solved))
    {
        gathered.push_back(make_diagnostic(diagnostic_kind::unresolved_edges, unresolved_edges_sentence));
    }
    if (is_complete(gathered, solved))
    {
        std::ranges::move(reports.holed.value, std::back_inserter(gathered));
    }
    return gathered;
}

bool is_complete(std::span<diagnostic const> gathered, graph const& solved)
{
    bool const is_blocked = std::ranges::any_of(gathered, is_blocking, &diagnostic::kind);
    return !is_blocked && !solved.interior_edges.empty();
}

bool has_unresolved_edge(graph const& solved)
{
    return std::ranges::any_of(solved.interior_edges, [&solved](interior_edge const& interior) {
        return !get_edge(solved, interior.edge_id).target.has_value();
    });
}
}

#include "fp_guard_end.h"
