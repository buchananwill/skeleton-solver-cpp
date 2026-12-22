#pragma once

#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct fill_row
{
    std::string name;
    skeleton_solver_demo::solve_input input;
    skeleton_solver_demo::canvas_view view;
    std::vector<skeleton_solver_demo::fill_span> expected;
};

// The spans of a crossing between slanted edges are no dyadic fractions, as the share along an edge is not.
inline constexpr double span_tolerance = 1e-9;

// Rows that draw shapes on a canvas of 40 by 30 at scale 1, centred, where a caller's y is 30 less the canvas's.
[[nodiscard]] std::vector<fill_row> make_shape_fill_rows();
// Rows that give nothing, and shapes that the canvas clips.
[[nodiscard]] std::vector<fill_row> make_refused_fill_rows();
}
