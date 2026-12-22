#include "interactive_demo_pointer_rows.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>

namespace skeleton_solver_tests::detail
{
skeleton_solver_demo::canvas_view make_pointer_view(skeleton_solver_demo::points_per_length scale,
                                                    skeleton_solver::vector2 centre)
{
    return {
        .size = {.width = skeleton_solver_demo::canvas_width{880}, .height = skeleton_solver_demo::canvas_height{880}},
        .camera = {.scale = scale, .centre = centre}};
}

skeleton_solver_demo::canvas_view make_starting_view()
{
    return make_pointer_view(skeleton_solver_demo::points_per_length{1}, {.x = 400, .y = 400});
}

skeleton_solver_demo::canvas_point to_canvas(skeleton_solver_demo::canvas_view view, skeleton_solver::vector2 point)
{
    std::optional<skeleton_solver_demo::canvas_point> const mapped = skeleton_solver_demo::map_to_canvas(view, point);
    EXPECT_TRUE(mapped.has_value());
    return mapped.value_or(skeleton_solver_demo::canvas_point{});
}
}
