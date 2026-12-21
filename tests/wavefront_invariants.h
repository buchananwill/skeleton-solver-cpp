#pragma once

#include <span>
#include <string>
#include <vector>

namespace skeleton_solver::detail
{
struct solver_state;
struct step_input;
}

namespace skeleton_solver_tests
{
// wavefront-check.ts checkWavefront (DIFF-33), a test-side port: the violations of W1 to W4 at a step boundary, over
// the step inputs still to run, and none when the wavefront is sound. It reads the links and the graph alone.
[[nodiscard]] std::vector<std::string>
find_wavefront_breaches(skeleton_solver::detail::solver_state const& state,
                        std::span<skeleton_solver::detail::step_input const> inputs);
}
