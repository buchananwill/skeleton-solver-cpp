#include "interactive_demo_inspection_fixtures.h"
#include "interactive_demo_inspection_rows.h"
#include "test_registry.h"

#include <skeleton_solver/canonical_polygon.h>

#include <gtest/gtest.h>

#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/session.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct removed_count_row
{
    std::string name;
    inspected_case shown;
    int expected{};
};

void check_removed_count(removed_count_row const& row);

void add_numbering_rows()
{
    std::vector<removed_count_row> const counts{
        {.name = "removed_count_sums_every_loop", .shown = inspected_case::removals, .expected = 2},
        {.name = "removed_count_is_0_where_nothing_was_removed", .shown = inspected_case::intact, .expected = 0},
        {.name = "removed_count_is_0_without_a_map", .shown = inspected_case::mapless, .expected = 0},
        {.name = "removed_count_is_0_for_a_refusal", .shown = inspected_case::refused, .expected = 0},
        {.name = "removed_count_is_0_with_no_outcome", .shown = inspected_case::unsolved, .expected = 0}};
    for (removed_count_row const& row : counts)
    {
        add_test("skeleton.interactive_demo.numbering." + row.name, [row] { check_removed_count(row); });
    }
}

void check_removed_count(removed_count_row const& row)
{
    EXPECT_EQ(skeleton_solver_demo::count_removed_vertices(make_inspected_session(row.shown)).value, row.expected);
}
}
