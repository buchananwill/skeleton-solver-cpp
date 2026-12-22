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
struct click_row
{
    std::string name;
    skeleton_solver_demo::solve_input input;
    skeleton_solver::vector2 pointer; // in the caller's units, at one point to a unit
    std::optional<skeleton_solver_demo::insert_vertex> expected;
};

// The position a double click far along an edge computes is what a share of 1e200 only approximates.
inline constexpr double far_tolerance = 1e-9;

[[nodiscard]] std::vector<click_row> make_reach_click_rows();
[[nodiscard]] std::vector<click_row> make_tie_click_rows();
[[nodiscard]] skeleton_solver_demo::insert_vertex insert_on_outline(int edge, skeleton_solver::vector2 position);
void add_click_table(std::vector<click_row> const& rows);
void check_click(click_row const& row);
void check_insertion(std::optional<skeleton_solver_demo::insert_vertex> const& made,
                     std::optional<skeleton_solver_demo::insert_vertex> const& expected);
void check_starting_click();
void check_far_click();

void add_click_rows()
{
    add_click_table(make_reach_click_rows());
    add_click_table(make_tie_click_rows());
    add_test("skeleton.interactive_demo.edit.click_worked_example_on_the_starting_input", check_starting_click);
    add_test("skeleton.interactive_demo.edit.click_on_an_edge_running_far_beyond_the_canvas", check_far_click);
}

void add_click_table(std::vector<click_row> const& rows)
{
    for (click_row const& row : rows)
    {
        add_test("skeleton.interactive_demo.edit.click_" + row.name, [row] { check_click(row); });
    }
}

skeleton_solver_demo::insert_vertex insert_on_outline(int edge, skeleton_solver::vector2 position)
{
    return {.edge = {.loop = skeleton_solver::loop_index{0}, .edge = skeleton_solver::input_edge_index{edge}},
            .position = position};
}

// One edge of length 400 up the y axis, closed by the same edge back.
std::vector<click_row> make_reach_click_rows()
{
    using skeleton_solver_demo::solve_input;
    solve_input const upright = make_loops_input({{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 400}}, .weights = {}}});
    solve_input const signed_zero =
        make_loops_input({{.vertices = {{.x = -0.0, .y = 0}, {.x = -0.0, .y = 400}}, .weights = {}}});
    solve_input const beyond_the_end =
        make_loops_input({{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 100}}, .weights = {}},
                          {.vertices = {{.x = -40, .y = 122}, {.x = 40, .y = 122}}, .weights = {}}});
    double const not_a_number = std::numeric_limits<double>::quiet_NaN();
    solve_input const unmappable = make_loops_input(
        {{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 400}, {.x = not_a_number, .y = 0}}, .weights = {}}});
    return {
        {.name = "inserts_at_the_closest_point",
         .input = upright,
         .pointer = {.x = 12, .y = 300},
         .expected = insert_on_outline(0, {.x = 0, .y = 300})},
        {.name = "keeps_the_bits_of_a_shared_coordinate",
         .input = signed_zero,
         .pointer = {.x = 12, .y = 300},
         .expected = insert_on_outline(0, {.x = -0.0, .y = 300})},
        {.name = "reaches_fifteen_points",
         .input = upright,
         .pointer = {.x = 15, .y = 300},
         .expected = insert_on_outline(0, {.x = 0, .y = 300})},
        {.name = "reaches_no_further", .input = upright, .pointer = {.x = 15.5, .y = 300}, .expected = std::nullopt},
        {.name = "within_eight_points_of_a_vertex_inserts_nothing",
         .input = upright,
         .pointer = {.x = 5, .y = 6},
         .expected = std::nullopt},
        {.name = "past_an_end_inserts_nothing",
         .input = upright,
         .pointer = {.x = 0, .y = 410},
         .expected = std::nullopt},
        {.name = "passes_over_a_nearer_edge_whose_closest_point_is_an_end",
         .input = beyond_the_end,
         .pointer = {.x = 0, .y = 110},
         .expected = skeleton_solver_demo::insert_vertex{.edge = {.loop = skeleton_solver::loop_index{1},
                                                                  .edge = skeleton_solver::input_edge_index{0}},
                                                         .position = {.x = 0, .y = 122}}},
        {.name = "on_edges_of_no_length_inserts_nothing",
         .input = make_loops_input({{.vertices = {corner_a, corner_a}, .weights = {}}}),
         .pointer = {.x = 0, .y = 12},
         .expected = std::nullopt},
        {.name = "passes_over_an_edge_with_an_unmappable_end",
         .input = unmappable,
         .pointer = {.x = 12, .y = 300},
         .expected = insert_on_outline(0, {.x = 0, .y = 300})},
        {.name = "keeps_the_bits_of_a_shared_y",
         .input = make_loops_input({{.vertices = {{.x = 0, .y = -0.0}, {.x = 400, .y = -0.0}}, .weights = {}}}),
         .pointer = {.x = 300, .y = 12},
         .expected = insert_on_outline(0, {.x = 300, .y = -0.0})},
        {.name = "where_no_position_lands_at_the_closest_point_inserts_nothing",
         .input =
             make_loops_input({{.vertices = {{.x = -far_beyond, .y = 0}, {.x = far_beyond, .y = 0}}, .weights = {}}}),
         .pointer = {.x = 100, .y = 8},
         .expected = std::nullopt},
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
         .expected = insert_on_outline(0, {.x = 0, .y = 50})},
        {.name = "tie_goes_to_the_lower_loop",
         .input = make_loops_input({strip, strip}),
         .pointer = {.x = -5, .y = 50},
         .expected = insert_on_outline(0, {.x = 0, .y = 50})},
        {.name = "takes_the_nearer_of_two_edges",
         .input = make_loops_input({strip}),
         .pointer = {.x = 12, .y = 50},
         .expected = insert_on_outline(2, {.x = 20, .y = 50})},
    };
}

void check_click(click_row const& row)
{
    skeleton_solver_demo::canvas_view const view = make_pointer_view(skeleton_solver_demo::points_per_length{1}, {});
    check_insertion(skeleton_solver_demo::make_insert_edit(row.input, view, to_canvas(view, row.pointer)),
                    row.expected);
}

void check_insertion(std::optional<skeleton_solver_demo::insert_vertex> const& made,
                     std::optional<skeleton_solver_demo::insert_vertex> const& expected)
{
    ASSERT_EQ(made.has_value(), expected.has_value());
    if (made && expected)
    {
        EXPECT_TRUE(made->edge == expected->edge)
            << "loop " << made->edge.loop.value << " edge " << made->edge.edge.value;
        check_same_point(made->position, expected->position);
    }
}

// Canvas 18: the L at unit size on 880 by 880, a double click twelve points right of edge 0 inserts (0, 300).
void check_starting_click()
{
    skeleton_solver_demo::solve_input const starting = skeleton_solver_demo::make_starting_input();
    check_insertion(skeleton_solver_demo::make_insert_edit(starting, make_starting_view(), {.x = 52, .y = 540}),
                    insert_on_outline(0, {.x = 0, .y = 300}));
}

// Edge 0 runs up the y axis, from its near end in one input and from its far end in the other.
void check_far_click()
{
    skeleton_solver::vector2 const near_end{.x = 0, .y = 0};
    skeleton_solver::vector2 const far_end{.x = 0, .y = far_beyond};
    skeleton_solver::vector2 const aside{.x = 400, .y = 0};
    skeleton_solver_demo::solve_input const inputs[]{
        make_loops_input({{.vertices = {near_end, far_end, aside}, .weights = {}}}),
        make_loops_input({{.vertices = {far_end, near_end, aside}, .weights = {}}})};
    skeleton_solver_demo::canvas_view const view = make_pointer_view(skeleton_solver_demo::points_per_length{1}, {});
    for (skeleton_solver_demo::solve_input const& input : inputs)
    {
        std::optional<skeleton_solver_demo::insert_vertex> const made =
            skeleton_solver_demo::make_insert_edit(input, view, to_canvas(view, {.x = 12, .y = 300}));
        ASSERT_TRUE(made.has_value());
        skeleton_solver_demo::insert_vertex const& inserted = *made;
        EXPECT_EQ(inserted.edge.edge.value, 0);
        EXPECT_EQ(inserted.position.x, 0);
        EXPECT_NEAR(inserted.position.y, 300, far_tolerance);
    }
}
}
