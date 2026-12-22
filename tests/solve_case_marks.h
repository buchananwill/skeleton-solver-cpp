#pragma once

// Which rows a case of the corpus or the families has (single-loop proof decisions 7, 11 and 17). The cases that a
// row cannot learn from an index are listed here by id, as reading every record to register the rows would cost each
// suite's process the whole corpus.
namespace skeleton_solver_tests::detail
{
struct listed_case;

// A step row: the case's bits, or its refusal, are a green test's expectation.
[[nodiscard]] bool has_step_row(listed_case const& listed);
// A soundness row: every solved single-loop case but `unwound`.
[[nodiscard]] bool has_soundness_row(listed_case const& listed);
// Every solved single-loop case, `unwound` included.
[[nodiscard]] bool is_solved_single_loop(listed_case const& listed);
}
