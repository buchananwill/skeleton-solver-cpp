#pragma once

#include <cstddef>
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

// A comb of comb_edges vertical edges that each cross every row of a canvas of this height, so it takes comb_edges
// times that many crossings; it fills rows_filled rows of comb_edges / 2 spans each.
struct comb_row
{
    std::string name;
    skeleton_solver_demo::canvas_height height;
    std::size_t rows_filled{};
};

inline constexpr int comb_edges = 2048;
inline constexpr int spans_per_comb_row = comb_edges / 2;

// The spans of a crossing between slanted edges are no dyadic fractions, as the share along an edge is not.
inline constexpr double span_tolerance = 1e-9;

// Rows that draw shapes on a canvas of 40 by 30 at scale 1, centred, where a caller's y is 30 less the canvas's.
[[nodiscard]] std::vector<fill_row> make_shape_fill_rows();
// Rows that give nothing, and shapes that the canvas clips.
[[nodiscard]] std::vector<fill_row> make_refused_fill_rows();
// Rows of a canvas whose height is no whole number of rows, or no number of rows at all.
[[nodiscard]] std::vector<fill_row> make_height_fill_rows();
// Rows of a canvas tall enough to put the crossings beyond max_fill_crossings.
[[nodiscard]] std::vector<fill_row> make_tall_fill_rows();
[[nodiscard]] std::vector<comb_row> make_comb_rows();
[[nodiscard]] skeleton_solver_demo::solve_input make_comb_input(skeleton_solver_demo::canvas_height height);
[[nodiscard]] skeleton_solver_demo::canvas_view make_comb_view(skeleton_solver_demo::canvas_height height);
}
