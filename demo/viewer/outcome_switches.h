#pragma once

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
// Which outcome of an opened case is shown, and the jump to its first failed step.
void draw_outcome_switches(session& changed);
}
