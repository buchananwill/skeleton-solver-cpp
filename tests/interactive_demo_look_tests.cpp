#include "interactive_demo_point_bits.h"
#include "interactive_demo_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <limits>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::element_class;
using skeleton_solver_demo::emphasis;

using dash_list = std::vector<std::array<canvas_point, 2>>;

struct size_row
{
    std::string name;
    element_class drawn_as{};
    double stroke{};
    double dot{};
    double selected_dot{};
};

struct dash_row
{
    std::string name;
    std::array<canvas_point, 2> line;
    dash_list expected;
};

// What the spec writes as 1.5 and 4.5 is exact, and a dash along a slant is not.
inline constexpr double dash_tolerance = 1e-9;

[[nodiscard]] std::vector<size_row> make_size_rows();
[[nodiscard]] std::vector<dash_row> make_dash_rows();
void check_size(size_row const& row);
void check_dashes(dash_row const& row);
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
    add_test("skeleton.interactive_demo.look.dashes_the_last_is_cut_at_the_second_end_by_bits",
             check_last_dash_ends_at_the_second_end);
    add_test("skeleton.interactive_demo.look.selection_and_label_values", check_selection_values);
}

// The table of canvas 8; `failed` is no stroke or dot, and has the size 0.
std::vector<size_row> make_size_rows()
{
    return {
        {.name = "outline", .drawn_as = element_class::outline, .stroke = 2, .dot = 4, .selected_dot = 7},
        {.name = "hole", .drawn_as = element_class::hole, .stroke = 2, .dot = 4, .selected_dot = 7},
        {.name = "vertex_has_no_stroke", .drawn_as = element_class::vertex, .stroke = 0, .dot = 7, .selected_dot = 7},
        {.name = "skeleton", .drawn_as = element_class::skeleton, .stroke = 1.5, .dot = 4, .selected_dot = 7},
        {.name = "open", .drawn_as = element_class::open, .stroke = 1.5, .dot = 4, .selected_dot = 7},
        {.name = "unresolved", .drawn_as = element_class::unresolved, .stroke = 1.5, .dot = 4, .selected_dot = 7},
        {.name = "culled", .drawn_as = element_class::culled, .stroke = 1.5, .dot = 4, .selected_dot = 7},
        {.name = "newly_targeted",
         .drawn_as = element_class::newly_targeted,
         .stroke = 4.5,
         .dot = 4,
         .selected_dot = 7},
        {.name = "mark_ring_is_12_and_selecting_it_changes_nothing",
         .drawn_as = element_class::mark,
         .stroke = 3,
         .dot = 12,
         .selected_dot = 12},
        {.name = "failed_is_no_stroke_or_dot",
         .drawn_as = element_class::failed,
         .stroke = 0,
         .dot = 0,
         .selected_dot = 0},
    };
}

void check_size(size_row const& row)
{
    EXPECT_TRUE(have_same_bits("stroke", "expected stroke", skeleton_solver_demo::get_stroke_width(row.drawn_as).value,
                               row.stroke));
    EXPECT_TRUE(have_same_bits("dot", "expected dot",
                               skeleton_solver_demo::get_dot_radius(row.drawn_as, emphasis::none).value, row.dot));
    EXPECT_TRUE(have_same_bits("dimmed dot", "expected dot",
                               skeleton_solver_demo::get_dot_radius(row.drawn_as, emphasis::dimmed).value, row.dot));
    EXPECT_TRUE(have_same_bits("selected dot", "expected selected dot",
                               skeleton_solver_demo::get_dot_radius(row.drawn_as, emphasis::selected).value,
                               row.selected_dot));
}

std::vector<dash_row> make_dash_rows()
{
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    constexpr double infinity = std::numeric_limits<double>::infinity();
    return {
        {.name = "of_25_points_are_two_dashes_and_a_cut_third",
         .line = {{{.x = 0, .y = 0}, {.x = 25, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 6, .y = 0}}},
                      {{{.x = 10, .y = 0}, {.x = 16, .y = 0}}},
                      {{{.x = 20, .y = 0}, {.x = 25, .y = 0}}}}},
        {.name = "begin_at_the_first_end",
         .line = {{{.x = 25, .y = 0}, {.x = 0, .y = 0}}},
         .expected = {{{{.x = 25, .y = 0}, {.x = 19, .y = 0}}},
                      {{{.x = 15, .y = 0}, {.x = 9, .y = 0}}},
                      {{{.x = 5, .y = 0}, {.x = 0, .y = 0}}}}},
        {.name = "along_a_slant_of_3_4_5_scaled_by_10",
         .line = {{{.x = 0, .y = 0}, {.x = 30, .y = 40}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 3.6, .y = 4.8}}},
                      {{{.x = 6, .y = 8}, {.x = 9.6, .y = 12.8}}},
                      {{{.x = 12, .y = 16}, {.x = 15.6, .y = 20.8}}},
                      {{{.x = 18, .y = 24}, {.x = 21.6, .y = 28.8}}},
                      {{{.x = 24, .y = 32}, {.x = 27.6, .y = 36.8}}}}},
        {.name = "of_4_points_are_one_short_dash",
         .line = {{{.x = 0, .y = 0}, {.x = 4, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 4, .y = 0}}}}},
        {.name = "of_10_points_are_one_dash_and_no_second",
         .line = {{{.x = 0, .y = 0}, {.x = 10, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 6, .y = 0}}}}},
        {.name = "of_10_and_a_half_points_end_in_a_dash_of_a_half",
         .line = {{{.x = 0, .y = 0}, {.x = 10.5, .y = 0}}},
         .expected = {{{{.x = 0, .y = 0}, {.x = 6, .y = 0}}}, {{{.x = 10, .y = 0}, {.x = 10.5, .y = 0}}}}},
        {.name = "of_no_length_are_none", .line = {{{.x = 3, .y = 3}, {.x = 3, .y = 3}}}, .expected = {}},
        {.name = "to_a_point_that_is_not_a_number_are_none",
         .line = {{{.x = 0, .y = 0}, {.x = not_a_number, .y = 0}}},
         .expected = {}},
        {.name = "to_a_point_at_infinity_are_none",
         .line = {{{.x = 0, .y = 0}, {.x = infinity, .y = 0}}},
         .expected = {}},
        {.name = "of_a_line_too_long_to_be_clipped_are_none",
         .line = {{{.x = 0, .y = 0}, {.x = 2e6, .y = 0}}},
         .expected = {}},
    };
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
