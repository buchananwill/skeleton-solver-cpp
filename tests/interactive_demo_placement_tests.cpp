#include "interactive_demo_edit_rows.h"
#include "interactive_demo_point_bits.h"
#include "interactive_demo_pointer_rows.h"
#include "interactive_demo_rows.h"
#include "same_bits.h"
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
// On 880 by 880 at one point to a unit, so that a hole's half side is 44.
struct placement_row
{
    std::string name;
    skeleton_solver_demo::solve_input input;
    skeleton_solver::vector2 centre; // where the pointer is, in the caller's units
    bool is_added{};
};

// A half side that comes of dividing by the scale 0.6 is what that division only approximates.
inline constexpr double half_side_tolerance = 1e-12;

[[nodiscard]] std::vector<placement_row> make_outline_placement_rows();
[[nodiscard]] std::vector<placement_row> make_hole_placement_rows();
void add_placement_table(std::vector<placement_row> const& rows);
void check_placement(placement_row const& row);
void check_half_side_of_an_oblong_canvas();
void check_corner_on_a_slant_whose_products_round();
void check_placement_on_no_canvas();

void add_placement_rows()
{
    add_placement_table(make_outline_placement_rows());
    add_placement_table(make_hole_placement_rows());
    add_test("skeleton.interactive_demo.edit.place_hole_of_a_twentieth_of_the_smaller_visible_extent",
             check_half_side_of_an_oblong_canvas);
    add_test("skeleton.interactive_demo.edit.place_hole_on_no_canvas_adds_nothing", check_placement_on_no_canvas);
    add_test("skeleton.interactive_demo.edit.place_hole_with_a_corner_on_a_slant_whose_products_round",
             check_corner_on_a_slant_whose_products_round);
}

void add_placement_table(std::vector<placement_row> const& rows)
{
    for (placement_row const& row : rows)
    {
        add_test("skeleton.interactive_demo.edit.place_hole_" + row.name, [row] { check_placement(row); });
    }
}

std::vector<placement_row> make_outline_placement_rows()
{
    using skeleton_solver_demo::solve_input;
    solve_input const starting = skeleton_solver_demo::make_starting_input();
    solve_input const triangle =
        make_loops_input({{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 400}, {.x = 400, .y = 0}}, .weights = {}}});
    solve_input const bowtie =
        make_loops_input({{.vertices = {{.x = 0, .y = 0}, {.x = 400, .y = 400}, {.x = 400, .y = 0}, {.x = 0, .y = 400}},
                           .weights = {}}});
    solve_input const unfinished = make_loops_input(
        {{.vertices = {{.x = 0, .y = 0}, {.x = 0, .y = 800}, {.x = std::numeric_limits<double>::infinity(), .y = 0}},
          .weights = {}}});
    return {
        {.name = "inside_the_outline", .input = starting, .centre = {.x = 200, .y = 200}, .is_added = true},
        {.name = "at_the_reflex_corner", .input = starting, .centre = {.x = 400, .y = 400}, .is_added = false},
        {.name = "outside_the_outline", .input = starting, .centre = {.x = 600, .y = 600}, .is_added = false},
        {.name = "across_an_edge", .input = starting, .centre = {.x = 20, .y = 200}, .is_added = false},
        {.name = "with_a_side_on_an_edge", .input = starting, .centre = {.x = 44, .y = 200}, .is_added = false},
        {.name = "a_unit_off_an_edge", .input = starting, .centre = {.x = 45, .y = 200}, .is_added = true},
        {.name = "with_a_corner_on_a_slant", .input = triangle, .centre = {.x = 156, .y = 156}, .is_added = false},
        {.name = "a_unit_off_a_slant", .input = triangle, .centre = {.x = 155, .y = 155}, .is_added = true},
        {.name = "in_a_lobe_of_a_crossing_outline", .input = bowtie, .centre = {.x = 60, .y = 200}, .is_added = true},
        {.name = "between_the_lobes_of_a_crossing_outline",
         .input = bowtie,
         .centre = {.x = 200, .y = 340},
         .is_added = false},
        {.name = "with_a_vertex_that_is_not_finite",
         .input = unfinished,
         .centre = {.x = 200, .y = 200},
         .is_added = false},
        {.name = "with_no_loops", .input = solve_input{}, .centre = {.x = 200, .y = 200}, .is_added = false},
    };
}

std::vector<placement_row> make_hole_placement_rows()
{
    skeleton_solver_demo::input_loop const outline = skeleton_solver_demo::make_starting_input().loops.front();
    skeleton_solver_demo::input_loop const wide{
        .vertices = {{.x = 100, .y = 100}, {.x = 300, .y = 100}, {.x = 300, .y = 300}, {.x = 100, .y = 300}},
        .weights = {}};
    skeleton_solver_demo::input_loop const inner{
        .vertices = {{.x = 190, .y = 190}, {.x = 210, .y = 190}, {.x = 210, .y = 210}, {.x = 190, .y = 210}},
        .weights = {}};
    skeleton_solver_demo::input_loop const speck{.vertices = {{.x = 200, .y = 200}}, .weights = {}};
    return {
        {.name = "inside_another_hole",
         .input = make_loops_input({outline, wide}),
         .centre = {.x = 200, .y = 200},
         .is_added = false},
        {.name = "around_another_hole",
         .input = make_loops_input({outline, inner}),
         .centre = {.x = 200, .y = 200},
         .is_added = false},
        {.name = "across_another_hole",
         .input = make_loops_input({outline, wide}),
         .centre = {.x = 320, .y = 200},
         .is_added = false},
        {.name = "clear_of_another_hole",
         .input = make_loops_input({outline, wide}),
         .centre = {.x = 600, .y = 200},
         .is_added = true},
        {.name = "over_a_loop_of_one_vertex",
         .input = make_loops_input({outline, speck}),
         .centre = {.x = 210, .y = 210},
         .is_added = false},
    };
}

void check_placement(placement_row const& row)
{
    skeleton_solver_demo::canvas_view const view = make_starting_view();
    std::optional<skeleton_solver_demo::add_hole> const made =
        skeleton_solver_demo::make_hole_edit(row.input, view, to_canvas(view, row.centre));
    ASSERT_EQ(made.has_value(), row.is_added);
    if (made)
    {
        EXPECT_TRUE(have_same_bits("half side", "expected half side", made->half_side.value, 44.0));
        check_same_point(made->centre, row.centre);
    }
}

// Viewer 24's table: the L fitted on 800 by 600, at scale 0.6, gives a half side of 50.
void check_half_side_of_an_oblong_canvas()
{
    skeleton_solver_demo::canvas_view const view{
        .size = {.width = skeleton_solver_demo::canvas_width{800}, .height = skeleton_solver_demo::canvas_height{600}},
        .camera = {.scale = skeleton_solver_demo::points_per_length{0.6}, .centre = {.x = 400, .y = 400}}};
    std::optional<skeleton_solver_demo::add_hole> const made = skeleton_solver_demo::make_hole_edit(
        skeleton_solver_demo::make_starting_input(), view, to_canvas(view, {.x = 200, .y = 200}));
    ASSERT_TRUE(made.has_value());
    skeleton_solver_demo::add_hole const& hole = *made;
    EXPECT_NEAR(hole.half_side.value, 50, half_side_tolerance);
}

// The box's corner (side, side) lies on the edge from (0, 0) to (slant_end, slant_end), and slant_end times side is no
// double.
void check_corner_on_a_slant_whose_products_round()
{
    double const side = 134217729;      // 2^27 + 1
    double const slant_end = 268435457; // 2^28 + 1
    skeleton_solver_demo::solve_input const triangle = make_loops_input(
        {{.vertices = {{.x = 0, .y = 0}, {.x = slant_end, .y = slant_end}, {.x = 0, .y = slant_end}}, .weights = {}}});
    skeleton_solver_demo::canvas_view const view =
        make_pointer_view(skeleton_solver_demo::points_per_length{1}, {.x = side, .y = side});
    skeleton_solver::vector2 const centre{.x = side - 44, .y = side + 44};
    EXPECT_FALSE(skeleton_solver_demo::make_hole_edit(triangle, view, to_canvas(view, centre)).has_value());
}

void check_placement_on_no_canvas()
{
    skeleton_solver_demo::solve_input const starting = skeleton_solver_demo::make_starting_input();
    double const no_heights[]{std::numeric_limits<double>::quiet_NaN(), 0.0};
    for (double const height : no_heights)
    {
        skeleton_solver_demo::canvas_view const view{
            .size = {.width = skeleton_solver_demo::canvas_width{880},
                     .height = skeleton_solver_demo::canvas_height{height}},
            .camera = {.scale = skeleton_solver_demo::points_per_length{1}, .centre = {.x = 400, .y = 400}}};
        EXPECT_FALSE(skeleton_solver_demo::make_hole_edit(starting, view, {.x = 240, .y = 640}).has_value())
            << "height " << height;
    }
}
}
