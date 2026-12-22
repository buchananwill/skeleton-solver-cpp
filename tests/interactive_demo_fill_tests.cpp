#include "interactive_demo_fill_rows.h"
#include "interactive_demo_rows.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_fill_table(std::vector<fill_row> const& rows);
void check_fill(fill_row const& row);

void add_fill_rows()
{
    add_fill_table(make_shape_fill_rows());
    add_fill_table(make_refused_fill_rows());
}

void add_fill_table(std::vector<fill_row> const& rows)
{
    for (fill_row const& row : rows)
    {
        add_test("skeleton.interactive_demo.fill." + row.name, [row] { check_fill(row); });
    }
}

void check_fill(fill_row const& row)
{
    std::vector<skeleton_solver_demo::fill_span> const spans = skeleton_solver_demo::fill_even_odd(row.input, row.view);
    ASSERT_EQ(spans.size(), row.expected.size());
    for (std::size_t at = 0; at < spans.size(); ++at)
    {
        EXPECT_EQ(spans[at].row.value, row.expected[at].row.value) << "span " << at;
        EXPECT_NEAR(spans[at].left.value, row.expected[at].left.value, span_tolerance) << "span " << at;
        EXPECT_NEAR(spans[at].right.value, row.expected[at].right.value, span_tolerance) << "span " << at;
    }
}
}
