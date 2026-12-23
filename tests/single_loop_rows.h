#pragma once

#include <vector>

// The features of skeleton.single_loop, each over the cases `list_solve_cases` gives.
namespace skeleton_solver_tests::detail
{
struct listed_case;

// `unwound.<name>`: a widdershins loop given as it stands is incomplete and says so.
void add_unwound_rows(std::vector<listed_case> const& listed);
// `several_rings.<id>`: a holed roster case is refused at its first step, by name.
void add_several_rings_rows(std::vector<listed_case> const& listed);
// `skeleton.single_loop_invariants_<feature>.<id>`: no double of the outcome is NaN, infinite or -0.
void add_invariant_rows(std::vector<listed_case> const& listed);
// `skeleton.single_loop_diff_07_<feature>.<id>` and `skeleton.single_loop.diff_07.exhausted`: the step limit.
void add_step_limit_rows(std::vector<listed_case> const& listed);
// `diff_67.regular_27`, `diff_70` and `skeleton.single_loop_diff_71.comb`.
void add_named_deviation_rows(std::vector<listed_case> const& listed);
// `parity.<name>`: what the parity check makes of a case's mark and differences.
void add_parity_verdict_rows();
// `skeleton.single_loop_demo_<feature>.<id>`: the solved scene of a green corpus step row draws as its replay does.
void add_demo_rows(std::vector<listed_case> const& listed);
}
