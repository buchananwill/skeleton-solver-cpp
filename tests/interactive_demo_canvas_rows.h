#pragma once

#include <skeleton_solver/stepped_solve_result.h>

#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
// A canvas of 400 by 400 that shows the point (x, y) at (100 + 50 x, 300 - 50 y).
[[nodiscard]] skeleton_solver_demo::canvas_view make_canvas_view();

// The square (0,0), (0,4), (4,4), (4,0), solved: its corners are nodes 0 to 3 and its centre node 4, the exterior
// edges 0 to 3 run from the corners, and edges 4 to 7 from each corner to node 4. Its one snapshot, the step 0, holds
// edge 4 alone with a target.
[[nodiscard]] skeleton_solver_oracle::case_record make_canvas_record();
// The square with a fifth vertex (0,2) on its first edge, which the solve removed.
[[nodiscard]] skeleton_solver_oracle::case_record make_removal_record();
// The square (0,0), (4,0), (4,4), (0,4), given widdershins and so reversed by the solve.
[[nodiscard]] skeleton_solver_oracle::case_record make_reversed_record();

[[nodiscard]] skeleton_solver_demo::session make_shown_record(skeleton_solver_oracle::case_record const& record);
[[nodiscard]] skeleton_solver::stepped_solve_result& get_stepped(skeleton_solver_oracle::case_record& record);

// Each stroke as `<class> <x1>,<y1> <x2>,<y2>` and each dot as `<class> <x>,<y>`, rounded to integers and in the
// drawing's order, with ` selected` after one that is.
[[nodiscard]] std::vector<std::string> describe_strokes(skeleton_solver_demo::canvas_drawing const& drawing);
[[nodiscard]] std::vector<std::string> describe_dots(skeleton_solver_demo::canvas_drawing const& drawing);
// Each label as `<text> <x>,<y>`, a removed vertex's with ` removed` after it.
[[nodiscard]] std::vector<std::string> describe_labels(skeleton_solver_demo::canvas_drawing const& drawing);
// The strokes and dots of one class, strokes first.
[[nodiscard]] std::vector<std::string> describe_class(skeleton_solver_demo::canvas_drawing const& drawing,
                                                      skeleton_solver_demo::element_class drawn_as);
}
