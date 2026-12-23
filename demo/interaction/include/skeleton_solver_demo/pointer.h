#pragma once

#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo
{
struct add_hole;
struct insert_vertex;
struct move_vertex;
struct session;
struct solve_input;

struct vertex_drag
{
    loop_vertex vertex;
    skeleton_solver::vector2 from; // the vertex's position when pressed
    canvas_point pressed;
};

// The nearest point within 8 points of the pointer, else the nearest segment within 8, else nothing. An input vertex
// wins a tie with a node and an input edge with a graph edge; an exterior node and its edge are picked as the input's.
// While solving only the input is picked.
[[nodiscard]] selection pick_element(session const& shown, canvas_view view, canvas_point pointer);
// The vertex moved by the pointer's movement, nothing under 3 points of it or where no finite position results.
[[nodiscard]] std::optional<move_vertex> make_drag_edit(vertex_drag drag, canvas_view view, canvas_point pointer);
// The vertex that a double click inserts: the closest point of the nearest input edge within 15 points, nothing within
// 8 points of an input vertex or where the closest point of every edge in reach is one of its ends.
[[nodiscard]] std::optional<insert_vertex> make_insert_edit(solve_input const& input, canvas_view view,
                                                            canvas_point pointer);
// A square at the pointer whose half side is a twentieth of the canvas's smaller extent in the caller's units, nothing
// unless all of it lies inside the outline and clear of every hole, touching no edge.
[[nodiscard]] std::optional<add_hole> make_hole_edit(solve_input const& input, canvas_view view, canvas_point pointer);
}
