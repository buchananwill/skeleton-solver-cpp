#pragma once

#include "canvas_lines.h"

#include <skeleton_solver/element_ids.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>
#include <vector>

namespace skeleton_solver_demo
{
struct session;
struct solve_input;
enum class element_class;
}

namespace skeleton_solver_demo::detail
{
struct input_line
{
    loop_edge edge;
    element_class drawn_as{};
    canvas_ends ends;
};

struct input_point
{
    loop_vertex vertex;
    std::optional<canvas_point> at; // nothing where the vertex cannot be mapped
};

// Every loop's edges and vertices, loop by loop and each in the input's order.
[[nodiscard]] std::vector<input_line> make_input_lines(solve_input const& input, canvas_view view);
[[nodiscard]] std::vector<input_point> make_input_points(solve_input const& input, canvas_view view);
// What the shown result's loop map says of an input vertex: nothing where there is no result or the map does not hold
// the vertex, and an empty node where the solve removed it.
[[nodiscard]] std::optional<std::optional<skeleton_solver::node_id>> find_solved_node(session const& shown,
                                                                                      loop_vertex vertex);
[[nodiscard]] std::optional<skeleton_solver::edge_id> find_solved_edge(session const& shown, loop_edge edge);
void append_input_edges(canvas_drawing& drawing, session const& shown, canvas_view view);
void append_input_handles(canvas_drawing& drawing, session const& shown, canvas_view view);
// Marks a shown refusal's vertex or edge, else every edge of the loop it names.
void append_refusal_marks(canvas_drawing& drawing, session const& shown, canvas_view view);
}
