#pragma once

#include <skeleton_solver/vector2.h>

#include <skeleton_solver_demo/session.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct picking_row
{
    std::string name;
    skeleton_solver_demo::session shown;
    skeleton_solver::vector2 pointer; // in the caller's units
    std::string expected;             // as describe_selection spells it
};

[[nodiscard]] std::vector<picking_row> make_input_picking_rows();
[[nodiscard]] std::vector<picking_row> make_graph_picking_rows();
}
