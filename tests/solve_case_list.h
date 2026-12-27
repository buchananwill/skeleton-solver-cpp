#pragma once

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <vector>

// The solver's corpus and families (single-loop proof decisions 1 and 11, holed proof decisions 1 and 12), as the
// solve's suites walk them.
namespace skeleton_solver_tests::detail
{
using solve_case_id = skeleton_solver::strong_value<struct solve_case_id_tag, std::string>;
using case_file_path = skeleton_solver::strong_value<struct case_file_path_tag, std::string>;
using trace_file_path = skeleton_solver::strong_value<struct trace_file_path_tag, std::string>;

enum class case_origin { corpus, family };

enum class case_shape {
    single_loop,
    unwound, // one loop wound against the solve's contract, given as it stands
    holed_roster,
    holed_sweep,
    holed_family,
};

// What the case's index says against its recorded bits.
enum class index_mark { none, marked };

struct listed_case
{
    solve_case_id id; // `<suite>_<name>` or `<family>_<name>`
    skeleton_solver_oracle::case_name name;
    case_origin origin{};
    case_shape shape{};
    index_mark mark{};
    std::optional<skeleton_solver_oracle::deviation_name> deviation{}; // a family's alone
    case_file_path record;                                             // relative to tests/oracle, as is the trace
    trace_file_path trace;
};

// Every case of the corpus and then of the families, or a test failure and whatever could be listed.
[[nodiscard]] std::vector<listed_case> list_solve_cases();
// One entry of the solve index as the list holds it, its shape given by its family's name.
[[nodiscard]] listed_case make_family_case(skeleton_solver_oracle::solve_case_entry const& entry);
// The case's record, or the fault that stopped its read; no test failure.
[[nodiscard]] skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_record>
read_listed_case_result(listed_case const& listed);
// The case's record, or nothing and a test failure.
[[nodiscard]] std::optional<skeleton_solver_oracle::case_record> read_listed_case(listed_case const& listed);
[[nodiscard]] std::optional<listed_case> find_listed_case(std::vector<listed_case> const& listed, std::string_view id);
[[nodiscard]] bool is_holed(case_shape shape);
// `skeleton.<suite>_<feature>`, the feature being the part of the cases that keeps the suite inside the time limit
// (single-loop proof decision 16).
[[nodiscard]] std::string make_suite_name(std::string_view suite, listed_case const& listed);
// `skeleton.<suite>_<feature>.<corpus or family>.<id>`
[[nodiscard]] std::string make_row_name(std::string_view suite, listed_case const& listed);
}
