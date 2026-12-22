#pragma once

#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_tests::detail
{
// A hand-written outline of four vertices weighted 1.5, 2, 3 and 4 and a hole of three, and what each session shows.
enum class inspected_case {
    removals, // a replayed record whose result removed outline vertex 1 and hole vertex 2, with three diagnostics
    intact,   // a replayed record that removed nothing and has no diagnostic
    mapless,  // a replayed record whose result holds no loop map
    refused,  // a replayed record that is a refusal of hole edge 2
    unsolved, // the input alone, with no outcome
    edited,   // the removals record after an edit of outline vertex 0, which hides the record
};

[[nodiscard]] skeleton_solver_demo::session make_inspected_session(inspected_case which);
}
