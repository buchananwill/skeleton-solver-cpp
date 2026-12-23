#pragma once

#include <skeleton_solver_demo/canvas_view.h>
#include <string>
#include <vector>

namespace skeleton_solver
{
struct diagnostic;
struct input_refusal;
struct stepped_solve_result;
}

namespace skeleton_solver_oracle
{
struct case_record;
}

namespace skeleton_solver_demo
{
struct canvas_drawing;
struct session;
enum class element_class;
}

namespace skeleton_solver_tests::detail
{
using described_texts = std::vector<std::string>;

// A canvas of 400 by 400 that shows the point (x, y) at (100 + 50 x, 300 - 50 y).
[[nodiscard]] skeleton_solver_demo::canvas_view make_canvas_view();

// The square (0,0), (0,4), (4,4), (4,0), solved, with nodes 0 to 3 at its corners and 4 at its centre, exterior edges 0
// to 3 from corner to corner, edges 4 to 7 from each corner to node 4, and one snapshot, the step 0, in which edge 4
// alone has a target.
[[nodiscard]] skeleton_solver_oracle::case_record make_canvas_record();
// The square with a fifth vertex (0,2) on its first edge, which the solve removed.
[[nodiscard]] skeleton_solver_oracle::case_record make_removal_record();
// The square (0,0), (4,0), (4,4), (0,4), given widdershins and so reversed by the solve.
[[nodiscard]] skeleton_solver_oracle::case_record make_reversed_record();
// The square with the hole (1,1), (2,1), (2,2): the hole's corners are nodes 4 to 6, its edges 4 to 6, and edge 7 runs
// from node 4 to node 7 at (3,3).
[[nodiscard]] skeleton_solver_oracle::case_record make_holed_record();
// The square with node 0 moved to (10,0) and node 4 to (10,2), both right of the canvas.
[[nodiscard]] skeleton_solver_oracle::case_record make_clipped_record();

[[nodiscard]] skeleton_solver::stepped_solve_result& get_stepped(skeleton_solver_oracle::case_record& record);
// A causality violation of the offset oracle at edge 4.
[[nodiscard]] skeleton_solver::diagnostic make_edge_violation(std::string detail);
// The drawing on that canvas with its labels hidden.
[[nodiscard]] skeleton_solver_demo::canvas_drawing compose_plain(skeleton_solver_demo::session const& shown);
[[nodiscard]] skeleton_solver_demo::canvas_drawing compose_refused(skeleton_solver_oracle::case_record record,
                                                                   skeleton_solver::input_refusal refusal);

// Each stroke as `<class> <x1>,<y1> <x2>,<y2>` and each dot as `<class> <x>,<y>`, rounded to integers, in the drawing's
// order and with ` selected` or ` dimmed` after one that is.
[[nodiscard]] described_texts describe_strokes(skeleton_solver_demo::canvas_drawing const& drawing);
[[nodiscard]] described_texts describe_dots(skeleton_solver_demo::canvas_drawing const& drawing);
// Each label as `<text> <x>,<y>`, a removed vertex's with ` removed` after it.
[[nodiscard]] described_texts describe_labels(skeleton_solver_demo::canvas_drawing const& drawing);
// The labels of the drawing on that canvas with them shown.
[[nodiscard]] described_texts list_labels(skeleton_solver_demo::session const& shown);
// The strokes and dots of one class, strokes first.
[[nodiscard]] described_texts describe_class(skeleton_solver_demo::canvas_drawing const& drawing,
                                             skeleton_solver_demo::element_class drawn_as);
}
