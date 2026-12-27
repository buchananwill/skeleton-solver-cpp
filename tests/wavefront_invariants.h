#pragma once

#include <skeleton_solver/element_ids.h>

#include <span>
#include <string>
#include <vector>

namespace skeleton_solver::detail
{
struct failure_source;
struct solver_state;
struct step_input;
enum class step_failure_kind;
}

namespace skeleton_solver_tests
{
// Adds to `refused` the members of each input the step refused by name and the bisectors its step bore, which no step
// input holds again, as a refusal pushes nothing (node 8 6, SSC.D664, SSC.D667).
void add_refused_members(std::span<skeleton_solver::detail::step_failure_kind const> failures,
                         std::span<skeleton_solver::detail::failure_source const> sources,
                         std::vector<skeleton_solver::edge_id>& refused);

// wavefront-check.ts checkWavefront (DIFF-33), a test-side port: the violations of W1 to W4 at a step boundary, over
// the step inputs still to run, and none when the wavefront is sound; W3 does not ask a bisector of `refused` to stand
// in an input.
[[nodiscard]] std::vector<std::string>
find_wavefront_breaches(skeleton_solver::detail::solver_state const& state,
                        std::span<skeleton_solver::detail::step_input const> inputs,
                        std::span<skeleton_solver::edge_id const> refused);
}
