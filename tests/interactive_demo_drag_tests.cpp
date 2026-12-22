#include "interactive_demo_pointer_rows.h"
#include "interactive_demo_rows.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/pointer.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct drag_row
{
    std::string name;
    skeleton_solver_demo::points_per_length scale;
    skeleton_solver_demo::canvas_point pointer;       // the press is at (400, 300) and the vertex at (1, 2)
    std::optional<skeleton_solver::vector2> expected; // nothing where the movement is no edit
};

// The positions the rows write as decimals are what a division and a sum only approximate.
inline constexpr double dragged_tolerance = 1e-12;

[[nodiscard]] std::vector<drag_row> make_drag_rows();
void check_drag(drag_row const& row);

void add_drag_rows()
{
    for (drag_row const& row : make_drag_rows())
    {
        add_test("skeleton.interactive_demo.mapping.drag_" + row.name, [row] { check_drag(row); });
    }
}

std::vector<drag_row> make_drag_rows()
{
    using skeleton_solver::vector2;
    using skeleton_solver_demo::points_per_length;
    double const not_a_number = std::numeric_limits<double>::quiet_NaN();
    points_per_length const hundred{100};
    return {
        {.name = "worked_example",
         .scale = hundred,
         .pointer = {.x = 450, .y = 280},
         .expected = vector2{.x = 1.5, .y = 2.2}},
        {.name = "of_three_points_is_an_edit",
         .scale = hundred,
         .pointer = {.x = 403, .y = 300},
         .expected = vector2{.x = 1.03, .y = 2}},
        {.name = "of_three_points_down_lowers_y",
         .scale = hundred,
         .pointer = {.x = 400, .y = 303},
         .expected = vector2{.x = 1, .y = 1.97}},
        {.name = "under_three_points_is_none",
         .scale = hundred,
         .pointer = {.x = 402.9, .y = 300},
         .expected = std::nullopt},
        {.name = "of_two_points_each_way_is_none",
         .scale = hundred,
         .pointer = {.x = 402, .y = 302},
         .expected = std::nullopt},
        {.name = "with_no_scale_is_none",
         .scale = points_per_length{0},
         .pointer = {.x = 450, .y = 280},
         .expected = std::nullopt},
        {.name = "to_a_pointer_that_is_not_a_number_is_none",
         .scale = hundred,
         .pointer = {.x = not_a_number, .y = 280},
         .expected = std::nullopt},
        {.name = "to_no_finite_position_is_none",
         .scale = points_per_length{1e-308},
         .pointer = {.x = 450, .y = 280},
         .expected = std::nullopt},
    };
}

void check_drag(drag_row const& row)
{
    skeleton_solver_demo::vertex_drag const drag{
        .vertex = {.loop = skeleton_solver::loop_index{1}, .vertex = skeleton_solver::input_vertex_index{3}},
        .from = {.x = 1, .y = 2},
        .pressed = {.x = 400, .y = 300}};
    std::optional<skeleton_solver_demo::move_vertex> const made =
        skeleton_solver_demo::make_drag_edit(drag, make_pointer_view(row.scale, {}), row.pointer);
    ASSERT_EQ(made.has_value(), row.expected.has_value());
    if (made && row.expected)
    {
        EXPECT_EQ(made->vertex.loop.value, 1);
        EXPECT_EQ(made->vertex.vertex.value, 3);
        EXPECT_NEAR(made->position.x, row.expected->x, dragged_tolerance);
        EXPECT_NEAR(made->position.y, row.expected->y, dragged_tolerance);
    }
}
}
