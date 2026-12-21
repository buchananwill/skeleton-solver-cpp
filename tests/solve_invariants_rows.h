#pragma once

#include <functional>
#include <string>
#include <vector>

namespace skeleton_solver
{
struct solve_result;
}

// The plants of skeleton.solve_invariants: each breaks one rule of a sound solved result and names the findings that
// the break must produce.
namespace skeleton_solver_tests::detail
{
// Changes the result and returns the start of each finding that the change must cause; none where the plant found
// nothing to change.
using plant = std::function<std::vector<std::string>(skeleton_solver::solve_result&)>;

struct unsound_row
{
    std::string name;
    plant make_unsound;
};

[[nodiscard]] std::vector<unsound_row> make_unsound_rows();
}
