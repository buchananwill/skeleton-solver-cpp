// skeleton.solve_sound: a solved single-loop case is sound, and an exhibit holds its note's correct result
// (single-loop proof decisions 9, 11 and 19).
#include "case_solve.h"
#include "default_floor.h"
#include "finding_lines.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "solve_exhibit_checks.h"
#include "solve_invariants.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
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
            std::string const name =
                "skeleton.solve_sound." + std::string{detail::spell(listed.origin)} + "." + listed.id.value;
            add_test(name, [listed] { detail::check_sound_row(listed); });
        }
    }
}
}

namespace skeleton_solver_tests::detail
{
void check_sound_row(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome));
    skeleton_solver::solve_result const& result = std::get<skeleton_solver::stepped_solve_result>(outcome).result;
    std::vector<std::string> found = find_unsoundness(result, record->input.perceptual_floor.value_or(default_floor));
    std::vector<std::string> const breaches = find_exhibit_breaches(listed, record->input, result);
    found.insert(found.end(), breaches.begin(), breaches.end());
    EXPECT_TRUE(found.empty()) << join_findings(found);
}
}
