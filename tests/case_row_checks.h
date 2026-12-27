#pragma once

// The checks that a listed case's demo and step-limit rows make, whichever suite holds the row.
namespace skeleton_solver_tests::detail
{
struct listed_case;

// The solved scene draws the same SVG bytes as the replay of the case's record.
void check_demo_row(listed_case const& listed);
// The solve takes at most half the step limit, in steps and in interior edges (DIFF-07).
void check_step_limit_row(listed_case const& listed);
}
