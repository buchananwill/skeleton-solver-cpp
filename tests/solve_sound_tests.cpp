// skeleton.solve_sound: a solved single-loop case is sound, and an exhibit holds its note's correct result
// (single-loop proof decisions 9, 11 and 19).
#include "default_floor.h"
#include "finding_lines.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "solve_exhibit_checks.h"
#include "solve_invariants.h"
#include "solved_listed_case.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/solve_result.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_sound_row(listed_case const& listed);
void check_sound_row(listed_case const& listed);
}

namespace skeleton_solver_tests
{
void add_solve_sound_tests()
{
    for (detail::listed_case const& listed : detail::list_solve_cases())
    {
        if (detail::has_soundness_row(listed))
        {
            detail::add_sound_row(listed);
        }
    }
}
}

namespace skeleton_solver_tests::detail
{
void add_sound_row(listed_case const& listed)
{
    add_test(make_row_name("solve_sound", listed), [listed] { check_sound_row(listed); });
}

void check_sound_row(listed_case const& listed)
{
    std::optional<solved_case> const solved = solve_listed_case(listed);
    if (!solved)
    {
        return;
    }
    skeleton_solver::solve_result const& result = solved->solve.result;
    skeleton_solver_oracle::case_input const& input = solved->record.input;
    std::vector<std::string> found = find_unsoundness(result, input.perceptual_floor.value_or(default_floor));
    append_findings(found, find_exhibit_breaches(listed, input, result));
    expect_no_findings(found, "soundness");
}
}
