#include "interactive_demo_edit_rows.h"
#include "interactive_demo_point_bits.h"
#include "interactive_demo_pointer_rows.h"
#include "interactive_demo_rows.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct inserted_at
{
    int loop{};
    int edge{};
    skeleton_solver::vector2 position;
};

struct click_row
{
    std::string name;
    skeleton_solver_demo::solve_input input;
    skeleton_solver::vector2 pointer;    // in the caller's units, at one point to a unit
    std::optional<inserted_at> expected; // nothing where the click inserts nothing
};

[[nodiscard]] std::vector<click_row> make_reach_click_rows();
[[nodiscard]] std::vector<click_row> make_tie_click_rows();
void check_click(click_row const& row);
void check_starting_click();

void add_click_rows()
{
    for (click_row const& row : make_reach_click_rows())
    {
        add_test("skeleton.interactive_demo.edit.click_" + row.name, [row] { check_click(row); });
    }
    for (click_row const& row : make_tie_click_rows())
    {
        add_test("skeleton.interactive_demo.edit.click_" + row.name, [row] { check_click(row); });
    }
    add_test("skeleton.interactive_demo.edit.click_worked_example_on_the_starting_input", check_starting_click);
}

// One edge of length 800 up the y axis, closed by the same edge back.
std::vector<click_row> make_reach_click_rows()
{
    using skeleton_solver_demo::solve_input;
    solve_input const upright = make_loops_input({{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 800}}, .weights = {}}});
    solve_input const signed_zero =
        make_loops_input({{.vertices = {{.x = -0.0, .y = 0}, {.x = -0.0, .y = 800}}, .weights = {}}});
    solve_input const beyond_the_end =
        make_loops_input({{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 100}}, .weights = {}},
                          {.vertices = {{.x = -40, .y = 122}, {.x = 40, .y = 122}}, .weights = {}}});
    double const not_a_number = std::numeric_limits<double>::quiet_NaN();
    solve_input const unmappable = make_loops_input(
        {{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 800}, {.x = not_a_number, .y = 0}}, .weights = {}}});
    return {
        {.name = "inserts_at_the_closest_point",
         .input = upright,
         .pointer = {.x = 12, .y = 300},
         .expected = inserted_at{.loop = 0, .edge = 0, .position = {.x = 0, .y = 300}}},
        {.name = "keeps_the_bits_of_a_shared_coordinate",
         .input = signed_zero,
         .pointer = {.x = 12, .y = 300},
         .expected = inserted_at{.loop = 0, .edge = 0, .position = {.x = -0.0, .y = 300}}},
        {.name = "reaches_fifteen_points",
         .input = upright,
         .pointer = {.x = 15, .y = 300},
         .expected = inserted_at{.loop = 0, .edge = 0, .position = {.x = 0, .y = 300}}},
        {.name = "reaches_no_further", .input = upright, .pointer = {.x = 15.5, .y = 300}, .expected = std::nullopt},
        {.name = "within_eight_points_of_a_vertex_inserts_nothing",
         .input = upright,
         .pointer = {.x = 5, .y = 6},
         .expected = std::nullopt},
        {.name = "past_an_end_inserts_nothing",
         .input = upright,
         .pointer = {.x = 0, .y = 810},
         .expected = std::nullopt},
        {.name = "passes_over_a_nearer_edge_whose_closest_point_is_an_end",
         .input = beyond_the_end,
         .pointer = {.x = 0, .y = 110},
         .expected = inserted_at{.loop = 1, .edge = 0, .position = {.x = 0, .y = 122}}},
        {.name = "on_edges_of_no_length_inserts_nothing",
         .input = make_loops_input({{.vertices = {corner_a, corner_a}, .weights = {}}}),
         .pointer = {.x = 0, .y = 12},
         .expected = std::nullopt},
        {.name = "passes_over_an_edge_with_an_unmappable_end",
         .input = unmappable,
         .pointer = {.x = 12, .y = 300},
         .expected = inserted_at{.loop = 0, .edge = 0, .position = {.x = 0, .y = 300}}},
        {.name = "with_no_loops_inserts_nothing",
         .input = solve_input{},
         .pointer = corner_a,
         .expected = std::nullopt},
    };
}

std::vector<click_row> make_tie_click_rows()
{
    skeleton_solver_demo::input_loop const strip{
        .vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 100}, {.x = 20, .y = 100}, {.x = 20, .y = 0}}, .weights = {}};
    return {
        {.name = "tie_goes_to_the_lower_edge",
         .input = make_loops_input({strip}),
         .pointer = {.x = 10, .y = 50},
         .expected = inserted_at{.loop = 0, .edge = 0, .position = {.x = 0, .y = 50}}},
        {.name = "tie_goes_to_the_lower_loop",
         .input = make_loops_input({strip, strip}),
         .pointer = {.x = -5, .y = 50},
         .expected = inserted_at{.loop = 0, .edge = 0, .position = {.x = 0, .y = 50}}},
        {.name = "takes_the_nearer_of_two_edges",
         .input = make_loops_input({strip}),
         .pointer = {.x = 12, .y = 50},
         .expected = inserted_at{.loop = 0, .edge = 2, .position = {.x = 20, .y = 50}}},
    };
}

void check_click(click_row const& row)
{
    skeleton_solver_demo::canvas_view const view = make_pointer_view(skeleton_solver_demo::points_per_length{1}, {});
    std::optional<skeleton_solver_demo::insert_vertex> const made =
        skeleton_solver_demo::make_insert_edit(row.input, view, to_canvas(view, row.pointer));
    ASSERT_EQ(made.has_value(), row.expected.has_value());
    if (made && row.expected)
    {
        EXPECT_EQ(made->edge.loop.value, row.expected->loop);
        EXPECT_EQ(made->edge.edge.value, row.expected->edge);
        check_same_point(made->position, row.expected->position);
    }
}

// Canvas 18: the L at unit size on 880 by 880, a double click twelve points right of edge 0 inserts (0, 300).
void check_starting_click()
{
    skeleton_solver_demo::solve_input const starting = skeleton_solver_demo::make_starting_input();
    skeleton_solver_demo::canvas_view const view =
        make_pointer_view(skeleton_solver_demo::points_per_length{1}, {.x = 400, .y = 400});
    std::optional<skeleton_solver_demo::insert_vertex> const made =
        skeleton_solver_demo::make_insert_edit(starting, view, {.x = 52, .y = 540});
    ASSERT_TRUE(made.has_value());
    skeleton_solver_demo::insert_vertex const& inserted = *made;
    EXPECT_EQ(inserted.edge.loop.value, 0);
    EXPECT_EQ(inserted.edge.edge.value, 0);
    check_same_point(inserted.position, {.x = 0, .y = 300});
}
}
