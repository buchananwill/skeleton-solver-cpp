#include "fp_guard.h"

#include "solve_pipeline.h"

#include "bisection.h"
#include "boundary.h"
#include "causality_check.h"
#include "graph_denormalisation.h"
#include "holed_guard.h"
#include "public_doubles.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/solve_options.h"
#include "skeleton_solver/solve_result.h"
#include "skeleton_solver/vector2.h"
#include "solve_summary.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"

#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] solve_result solve_prepared(prepared_boundary prepared, step_observer const& observer);

solve_outcome solve_observed(std::span<vector2 const> outline, solve_options options, step_observer const& observer)
{
    boundary_outcome prepared = prepare_boundary(outline, options);
    if (std::holds_alternative<input_refusal>(prepared))
    {
        return std::get<input_refusal>(std::move(prepared));
    }
    return solve_prepared(std::get<prepared_boundary>(std::move(prepared)), observer);
}

// The holed guard reads the graph in unit space, where denormalising's rounding cannot read as a wrong answer, and the
// causality check reads it in caller space before any public double of it is settled.
solve_result solve_prepared(prepared_boundary prepared, step_observer const& observer)
{
    solver_state state = make_solver_state(prepared);
    initialise_wavefront(state);
    std::vector<step_failure_kind> failures = drive_steps(state, make_step_limit(state.graph), observer);
    std::vector<diagnostic> holed = find_violations_if_holed(state.graph, prepared.perceptual_floor);
    denormalise_graph(state.graph, prepared.normalisation);
    std::vector<diagnostic> causality =
        find_causality_violations(state.graph, prepared.perceptual_floor, prepared.normalisation.to_unit_scale);
    settle_public_doubles(state.graph);
    settle_public_doubles(causality);
    std::vector<diagnostic> diagnostics =
        gather_diagnostics({.boundary = boundary_reports{std::move(prepared.diagnostics)},
                            .failures = std::move(failures),
                            .solver = solver_reports{std::move(state.diagnostics)},
                            .causality = causality_reports{std::move(causality)},
                            .holed = holed_reports{std::move(holed)}},
                           state.graph);
    bool const complete = is_complete(diagnostics, state.graph);
    return solve_result{.graph = std::move(state.graph),
                        .diagnostics = std::move(diagnostics),
                        .loop_maps = std::move(prepared.loop_maps),
                        .normalisation = prepared.normalisation,
                        .complete = complete};
}
}

#include "fp_guard_end.h"
