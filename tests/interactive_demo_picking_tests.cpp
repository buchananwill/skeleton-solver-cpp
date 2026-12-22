#include "interactive_demo_picking_rows.h"
#include "interactive_demo_pointer_rows.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_tests::detail
{
void check_pick(picking_row const& row);

void add_picking_rows()
{
    for (picking_row const& row : make_input_picking_rows())
    {
        add_test("skeleton.interactive_demo.picking." + row.name, [row] { check_pick(row); });
    }
    for (picking_row const& row : make_graph_picking_rows())
    {
        add_test("skeleton.interactive_demo.picking." + row.name, [row] { check_pick(row); });
    }
}

skeleton_solver_demo::canvas_view make_pointer_view(skeleton_solver_demo::points_per_length scale,
                                                    skeleton_solver::vector2 centre)
{
    return {
        .size = {.width = skeleton_solver_demo::canvas_width{880}, .height = skeleton_solver_demo::canvas_height{880}},
        .camera = {.scale = scale, .centre = centre}};
}

skeleton_solver_demo::canvas_point to_canvas(skeleton_solver_demo::canvas_view view, skeleton_solver::vector2 point)
{
    std::optional<skeleton_solver_demo::canvas_point> const mapped = skeleton_solver_demo::map_to_canvas(view, point);
    EXPECT_TRUE(mapped.has_value());
    return mapped.value_or(skeleton_solver_demo::canvas_point{});
}

void check_pick(picking_row const& row)
{
    // The square's centre at 100 points to a unit, so that 0.08 units is the 8 points a press reaches.
    skeleton_solver_demo::canvas_view const view =
        make_pointer_view(skeleton_solver_demo::points_per_length{100}, {.x = 2, .y = 2});
    skeleton_solver_demo::selection const chosen =
        skeleton_solver_demo::pick_element(row.shown, view, to_canvas(view, row.pointer));
    EXPECT_EQ(describe_selection(chosen), row.expected);
}
}
