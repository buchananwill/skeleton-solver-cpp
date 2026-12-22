#include "interactive_demo_picking_rows.h"
#include "interactive_demo_pointer_rows.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>

#include <gtest/gtest.h>

#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_picking_table(std::vector<picking_row> const& rows);
void check_pick(picking_row const& row);

void add_picking_rows()
{
    add_picking_table(make_input_picking_rows());
    add_picking_table(make_graph_picking_rows());
}

void add_picking_table(std::vector<picking_row> const& rows)
{
    for (picking_row const& row : rows)
    {
        add_test("skeleton.interactive_demo.picking." + row.name, [row] { check_pick(row); });
    }
}

skeleton_solver_demo::selection select_vertex(int vertex)
{
    return skeleton_solver_demo::loop_vertex{.loop = skeleton_solver::loop_index{0},
                                             .vertex = skeleton_solver::input_vertex_index{vertex}};
}

skeleton_solver_demo::selection select_edge(int edge)
{
    return skeleton_solver_demo::loop_edge{.loop = skeleton_solver::loop_index{0},
                                           .edge = skeleton_solver::input_edge_index{edge}};
}

void check_pick(picking_row const& row)
{
    // The square's centre at 100 points to a unit, so that 0.08 units is the 8 points a press reaches.
    skeleton_solver_demo::canvas_view const view =
        make_pointer_view(skeleton_solver_demo::points_per_length{100}, {.x = 2, .y = 2});
    skeleton_solver_demo::selection const chosen =
        skeleton_solver_demo::pick_element(row.shown, view, to_canvas(view, row.pointer));
    EXPECT_TRUE(chosen == row.expected) << "picked " << describe_selection(chosen) << ", expected "
                                        << describe_selection(row.expected);
}
}
