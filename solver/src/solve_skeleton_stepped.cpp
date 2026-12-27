#include "fp_guard.h"

#include "skeleton_solver/solve_skeleton_stepped.h"

#include "graph_denormalisation.h"
#include "public_doubles.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/solve_options.h"
#include "skeleton_solver/solve_result.h"
#include "skeleton_solver/stepped_solve_result.h"
#include "skeleton_solver/vector2.h"
#include "solve_pipeline.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"

#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver
{
namespace detail
{
struct snapshot_record
{
    std::vector<graph> snapshots; // unit space until the solve returns
    std::optional<std::size_t> first_failed_snapshot;
};

void record_boundary(snapshot_record& record, graph const& reached, std::span<step_failure_kind const> failures);
}

stepped_solve_outcome solve_skeleton_stepped(std::span<vector2 const> outline, solve_options const& options)
{
    detail::snapshot_record record;
    solve_outcome outcome = detail::solve_observed(outline, options,
                                                   [&record](detail::solver_state const& state,
                                                             std::span<detail::step_input const> /*inputs*/,
                                                             std::span<detail::step_failure_kind const> failures,
                                                             std::span<detail::failure_source const> /*sources*/) {
                                                       detail::record_boundary(record, state.graph, failures);
                                                   });
    if (std::holds_alternative<input_refusal>(outcome))
    {
        return std::get<input_refusal>(std::move(outcome));
    }
    auto& result = std::get<solve_result>(outcome);
    for (graph& snapshot : record.snapshots)
    {
        detail::denormalise_graph(snapshot, result.normalisation);
        detail::settle_public_doubles(snapshot);
    }
    return stepped_solve_result{.snapshots = std::move(record.snapshots),
                                .result = std::move(result),
                                .first_failed_snapshot = record.first_failed_snapshot};
}

namespace detail
{
void record_boundary(snapshot_record& record, graph const& reached, std::span<step_failure_kind const> failures)
{
    record.snapshots.push_back(reached);
    bool const is_first_failure = !record.first_failed_snapshot && !failures.empty();
    if (is_first_failure)
    {
        record.first_failed_snapshot = record.snapshots.size() - 1;
    }
}
}
}

#include "fp_guard_end.h"
