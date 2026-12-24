#include "interactive_demo_look_rows.h"
#include "interactive_demo_point_bits.h"
#include "interactive_demo_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_colour.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::emphasis;

void check_size(size_row const& row);
void check_dashes(dash_row const& row);
void check_long_dashes(long_dash_row const& row);
void check_heading(heading_row const& row);
void check_last_dash_ends_at_the_second_end();
void check_selection_values();

void add_look_rows()
{
    for (size_row const& row : make_size_rows())
    {
        add_test("skeleton.interactive_demo.look.size_" + row.name, [row] { check_size(row); });
    }
    for (dash_row const& row : make_dash_rows())
    {
        add_test("skeleton.interactive_demo.look.dashes_" + row.name, [row] { check_dashes(row); });
    }
    for (long_dash_row const& row : make_long_dash_rows())
    {
        add_test("skeleton.interactive_demo.look.dashes_" + row.name, [row] { check_long_dashes(row); });
    }
    for (heading_row const& row : make_heading_rows())
    {
        add_test("skeleton.interactive_demo.look.heading_" + row.name, [row] { check_heading(row); });
    }
    add_test("skeleton.interactive_demo.look.dashes_the_last_is_cut_at_the_second_end_by_bits",
             check_last_dash_ends_at_the_second_end);
    add_test("skeleton.interactive_demo.look.selection_and_label_values", check_selection_values);
}

// The sizes are exact: the spec writes 1.5 and 4.5, which are dyadic fractions.
void check_size(size_row const& row)
{
    EXPECT_TRUE(have_same_bits("stroke", "expected stroke", skeleton_solver_demo::get_stroke_width(row.drawn_as).value,
                               row.stroke.value));
    EXPECT_TRUE(have_same_bits("dot", "expected dot",
                               skeleton_solver_demo::get_dot_radius(row.drawn_as, emphasis::none).value,
                               row.dot.value));
    EXPECT_TRUE(have_same_bits("dimmed dot", "expected dot",
                               skeleton_solver_demo::get_dot_radius(row.drawn_as, emphasis::dimmed).value,
                               row.dot.value));
    EXPECT_TRUE(have_same_bits("selected dot", "expected selected dot",
                               skeleton_solver_demo::get_dot_radius(row.drawn_as, emphasis::selected).value,
                               row.selected_dot.value));
}

void check_dashes(dash_row const& row)
{
    dash_list const dashes = skeleton_solver_demo::make_dashes(row.line);
    ASSERT_EQ(dashes.size(), row.expected.size());
    for (std::size_t at = 0; at < dashes.size(); ++at)
    {
        for (std::size_t end = 0; end < 2; ++end)
        {
            EXPECT_NEAR(dashes[at][end].x, row.expected[at][end].x, dash_tolerance) << "dash " << at;
            EXPECT_NEAR(dashes[at][end].y, row.expected[at][end].y, dash_tolerance) << "dash " << at;
        }
    }
}

void check_long_dashes(long_dash_row const& row)
{
    dash_list const dashes = skeleton_solver_demo::make_dashes({{{.x = 0, .y = 0}, {.x = row.length, .y = 0}}});
    ASSERT_EQ(dashes.size(), row.dashes);
    if (!dashes.empty())
    {
        check_same_point(dashes.front()[0], canvas_point{.x = 0, .y = 0});
        check_same_point(dashes.back()[0], row.last_dash[0]);
        check_same_point(dashes.back()[1], row.last_dash[1]);
    }
}

void check_heading(heading_row const& row)
{
    std::optional<skeleton_solver_demo::segment_heading> const heading = skeleton_solver_demo::find_heading(row.line);
    if (!row.expected)
    {
        EXPECT_FALSE(heading.has_value());
        return;
    }
    if (!heading)
    {
        ADD_FAILURE() << "no heading";
        return;
    }
    check_same_point(heading->step.value, row.expected->step.value);
    EXPECT_TRUE(have_same_bits("length", "expected length", heading->length.value, row.expected->length.value));
}

void check_last_dash_ends_at_the_second_end()
{
    canvas_point const to{.x = 23.7, .y = 9.1};
    dash_list const dashes = skeleton_solver_demo::make_dashes({{{.x = 1, .y = 2}, to}});
    ASSERT_EQ(dashes.size(), 3U);
    check_same_point(dashes.back()[1], to);
}

void check_selection_values()
{
    EXPECT_EQ(skeleton_solver_demo::selection_colour.value, 0x40c057U);
    EXPECT_TRUE(have_same_bits("margin", "3", skeleton_solver_demo::selection_margin.value, 3));
    EXPECT_TRUE(have_same_bits("label", "12", skeleton_solver_demo::label_font_size.value, 12));
    EXPECT_TRUE(have_same_bits("ring", "2", skeleton_solver_demo::mark_ring_width.value, 2));
    EXPECT_TRUE(have_same_bits("dimmed", "0.6", skeleton_solver_demo::dimmed_opacity.value, 0.6));
}
}
