#include "diagnostic_queries.h"
#include "holed_rows.h"
#include "solve_case_list.h"
#include "solve_case_marks.h"
#include "solved_listed_case.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <ranges>
#include <skeleton_solver_oracle/case_record.h>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
// The diagnostics that a named refusal adds to a result (holed solver decision 6).
inline constexpr std::array refusal_kinds{skeleton_solver::diagnostic_kind::multi_ring_step_refused,
                                          skeleton_solver::diagnostic_kind::simultaneous_across_rings};

void add_holed_refused_row(listed_case const& listed);
void check_holed_refused_row(listed_case const& listed);
[[nodiscard]] std::vector<skeleton_solver::diagnostic_kind>
list_refusal_kinds(std::vector<skeleton_solver::diagnostic> const& reports);

void add_holed_refused_rows(std::vector<listed_case> const& listed)
{
    for (listed_case const& each : listed)
    {
        if (is_refused_holed(each))
        {
            add_holed_refused_row(each);
        }
    }
}

void add_holed_refused_row(listed_case const& listed)
{
    add_test("skeleton.holed.refused." + listed.id.value, [listed] { check_holed_refused_row(listed); });
}

void check_holed_refused_row(listed_case const& listed)
{
    std::optional<solved_case> const solved = solve_listed_case(listed);
    if (!solved)
    {
        return;
    }
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(solved->record.outcome))
        << "upstream records a refusal of the input";
    std::vector<skeleton_solver::diagnostic_kind> const recorded =
        list_refusal_kinds(std::get<skeleton_solver::stepped_solve_result>(solved->record.outcome).result.diagnostics);
    ASSERT_EQ(recorded.size(), 1U) << "upstream's refusals";
    skeleton_solver::solve_result const& result = solved->solve.result;
    EXPECT_FALSE(result.complete);
    EXPECT_EQ(list_refusal_kinds(result.diagnostics), recorded);
    EXPECT_TRUE(has_diagnostic(result.diagnostics, skeleton_solver::diagnostic_kind::step_failure));
    EXPECT_TRUE(has_diagnostic(result.diagnostics, skeleton_solver::diagnostic_kind::unresolved_edges));
}

std::vector<skeleton_solver::diagnostic_kind>
list_refusal_kinds(std::vector<skeleton_solver::diagnostic> const& reports)
{
    std::vector<skeleton_solver::diagnostic_kind> kinds;
    std::ranges::copy_if(reports | std::views::transform(&skeleton_solver::diagnostic::kind), std::back_inserter(kinds),
                         [](skeleton_solver::diagnostic_kind kind) {
                             return std::ranges::find(refusal_kinds, kind) != refusal_kinds.end();
                         });
    return kinds;
}
}
