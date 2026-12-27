#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "step_failure.h"
#include "step_input.h"

#include <functional>
#include <span>
#include <vector>

// step-driver.ts and step-scope.ts: the steps of a solve.
namespace skeleton_solver
{
struct graph;

namespace detail
{
struct solver_state;

// The members of the input a step failure came from and the bisectors its step bore before failing, which upstream does
// not report; none for the step limit, which no input reaches.
struct failure_source
{
    std::vector<edge_id> edges;
};

struct step_output // AlgorithmStepOutput, and the source of each failure
{
    std::vector<step_input> child_steps;
    std::vector<step_failure_kind> failures;
    // One for each failure, in its order: add_failure is the solver's only writer of either vector, and writes both.
    std::vector<failure_source> failure_sources;
};

using step_limit = strong_value<struct step_limit_tag, int>; // of steps taken and of interior edges alike

// StepBoundaryHook: the inputs still to run, and the failures of the step just taken with their sources; an empty
// observer is not called.
using step_observer = std::function<void(solver_state const&, std::span<step_input const>,
                                         std::span<step_failure_kind const>, std::span<failure_source const>)>;

[[nodiscard]] step_limit make_step_limit(graph const& solved);
// stepAlgorithm: the inputs in their order over the one state.
[[nodiscard]] step_output advance_steps(solver_state& state, std::span<step_input const> inputs);
// tryToAcceptExteriorEdge for every wall.
void accept_closed_faces(solver_state& state);
// Where children remain and the steps or the interior edges have reached the limit: none remains, and the step fails.
void apply_step_limit(graph const& solved, int steps_taken, step_limit limit, step_output& output);
// driveSteps, from a state whose first bisectors are born: every step's failures, in order.
[[nodiscard]] std::vector<step_failure_kind> drive_steps(solver_state& state, step_limit limit,
                                                         step_observer const& observer);
}
}
