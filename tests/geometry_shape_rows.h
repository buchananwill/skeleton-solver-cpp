#pragma once

#include <skeleton_solver/graph.h>

#include <functional>
#include <string_view>
#include <vector>

// Geometry 14's conditions as hand-built graphs, each with the change that makes it malformed, read by the shape
// check's rows and by every entry's malformed rows.
namespace skeleton_solver_tests::detail
{
struct shape_check_row
{
    std::string_view name;
    skeleton_solver::graph scene;
    std::function<void(skeleton_solver::graph&)> corrupt;
};

[[nodiscard]] std::vector<shape_check_row> make_exterior_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_interior_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_non_finite_shape_rows();
}
