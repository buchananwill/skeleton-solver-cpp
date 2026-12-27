#pragma once

#include <string>
#include <vector>

// Which rows a case of the corpus or the families has (single-loop proof decisions 7, 11 and 17, holed proof decisions
// 8, 12 and 16). No index says that a record is refused or unsound, and reading every record to register the rows
// would cost each suite's process the whole corpus: the refused are listed by id, and the unsound are the soundness
// rows the manifest marks known red.
namespace skeleton_solver_tests::detail
{
struct listed_case;

// Every row the test manifest marks known red, or none and a test failure.
[[nodiscard]] std::vector<std::string> list_known_red_rows();
// A step row: the case's bits, or its refusal, are a green test's expectation.
[[nodiscard]] bool has_step_row(listed_case const& listed, std::vector<std::string> const& known_reds);
// A soundness row: every case but `unwound` and those refused by name.
[[nodiscard]] bool has_soundness_row(listed_case const& listed);
// Every solved single-loop case, `unwound` included.
[[nodiscard]] bool is_solved_single_loop(listed_case const& listed);
// A holed case that upstream refuses by name, incomplete with a refusal's diagnostic.
[[nodiscard]] bool is_refused_holed(listed_case const& listed);
// Every holed case, as none is a refusal of its input, those refused by name included.
[[nodiscard]] bool is_solved_holed(listed_case const& listed);
// A single-loop corpus case with a step row.
[[nodiscard]] bool has_single_loop_demo_row(listed_case const& listed, std::vector<std::string> const& known_reds);
// A holed corpus case with a step row: proof decision 12 names no family for the demo rows.
[[nodiscard]] bool has_holed_demo_row(listed_case const& listed, std::vector<std::string> const& known_reds);
}
