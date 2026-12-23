#pragma once

#include "solve_case_list.h"

#include <skeleton_solver/graph.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
// A graph handed to the instrument of `exhibit`, and the start of each finding it must cause; no line for a sound one.
struct exhibit_row
{
    std::string name;
    solve_case_id exhibit;
    std::vector<std::string> lines;
    skeleton_solver::graph solved;
};

[[nodiscard]] std::vector<exhibit_row> make_exhibit_rows();
}
