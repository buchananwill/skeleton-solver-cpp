#pragma once

#include <span>
#include <string>
#include <vector>

namespace skeleton_solver::detail
{
struct solver_state;
struct step_input;
enum class step_failure_kind;
}

namespace skeleton_solver_tests
{
// What the step before a boundary did, which decides whether W3 requires every live bisector to stand in an input.
enum class step_boundary {
    ordinary,
    // Every failure of the step is a refusal of a named kind, which drops its input by design (node 8 6), so the
    // bisectors it held stand in no input and no next step holds them (SSC.D661).
    after_named_refusal,
};

// `after_named_refusal` where the step just taken failed, and failed only by refusals of a named kind; `ordinary`
// otherwise, an unnamed step failure included.
[[nodiscard]] step_boundary find_step_boundary(std::span<skeleton_solver::detail::step_failure_kind const> failures);

// wavefront-check.ts checkWavefront (DIFF-33), a test-side port: the violations of W1 to W4 at a step boundary, over
// the step inputs still to run, and none when the wavefront is sound. After a named refusal, W3's clause that every
// live bisector stands in some input is not read; every other clause is.
[[nodiscard]] std::vector<std::string>
find_wavefront_breaches(skeleton_solver::detail::solver_state const& state,
                        std::span<skeleton_solver::detail::step_input const> inputs, step_boundary boundary);
}
