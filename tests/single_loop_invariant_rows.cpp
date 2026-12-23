#include "case_solve.h"
#include "finding_lines.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "test_registry.h"
#include "unsettled_doubles.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
void check_invariant_row(listed_case const& listed);

void add_invariant_rows(std::vector<listed_case> const& listed)
{
    for (listed_case const& each : listed)
    {
        add_test(make_suite_name("single_loop_invariants", each) + "." + each.id.value,
                 [each] { check_invariant_row(each); });
    }
}

void check_invariant_row(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    // A refusal holds no double.
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        expect_no_findings(find_unsettled_doubles(std::get<skeleton_solver::stepped_solve_result>(outcome)),
                           "unsettled doubles");
    }
}
}
