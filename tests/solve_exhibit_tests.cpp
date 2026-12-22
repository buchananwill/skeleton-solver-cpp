// skeleton.solve_invariants.exhibit_*: each exhibit instrument on a sound graph and on planted breaches, as the rows
// that run it on a solve are red whatever it returns.
#include "finding_lines.h"
#include "solve_case_list.h"
#include "solve_exhibit_checks.h"
#include "solve_exhibit_plants.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
void check_exhibit_row(exhibit_row const& row);
}

void add_solve_exhibit_tests()
{
    for (detail::exhibit_row const& row : detail::make_exhibit_rows())
    {
        add_test("skeleton.solve_invariants.exhibit_" + row.name, [row] { detail::check_exhibit_row(row); });
    }
}

namespace detail
{
void check_exhibit_row(exhibit_row const& row)
{
    listed_case const listed{.id = row.exhibit,
                             .name = {},
                             .origin = case_origin::family,
                             .shape = case_shape::single_loop,
                             .mark = index_mark::none,
                             .record = {},
                             .trace = {}};
    std::vector<std::string> const found = find_exhibit_breaches(
        listed, skeleton_solver_oracle::case_input{},
        skeleton_solver::solve_result{
            .graph = row.solved, .diagnostics = {}, .loop_maps = {}, .normalisation = {}, .complete = true});
    if (row.lines.empty())
    {
        expect_no_findings(found, "a sound graph");
    }
    for (std::string const& line : row.lines)
    {
        auto const is_start = [&line](std::string const& finding) { return finding.starts_with(line); };
        EXPECT_TRUE(std::ranges::any_of(found, is_start)) << "no finding starts with: " << line << join_findings(found);
    }
}
}
}
