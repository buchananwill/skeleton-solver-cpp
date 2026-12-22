#include "kept_selection.h"

#include <skeleton_solver/input_refusal.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
// A loop has as many edges as vertices, so one count ranges the index of either.
[[nodiscard]] bool is_held_element(solve_input const& input, skeleton_solver::loop_index loop, int element);
[[nodiscard]] bool is_held_selection(solve_input const& input, selection const& chosen);
[[nodiscard]] bool names_loop(selection const& chosen, skeleton_solver::loop_index loop);
[[nodiscard]] bool is_deleted_by(selection const& chosen, edit const& change);
[[nodiscard]] selection get_inserted_vertex(insert_vertex change);

selection keep_selection_after_change(selection previous, solve_input const& changed)
{
    return is_held_selection(changed, previous) ? previous : selection{};
}

selection keep_selection_after_edit(selection previous, solve_input const& edited, edit change)
{
    if (std::holds_alternative<insert_vertex>(change))
    {
        return get_inserted_vertex(std::get<insert_vertex>(change));
    }
    if (is_deleted_by(previous, change))
    {
        return selection{};
    }
    return keep_selection_after_change(previous, edited);
}

bool is_held_element(solve_input const& input, skeleton_solver::loop_index loop, int element)
{
    std::optional<std::size_t> const slot = find_index(loop.value, input.loops.size());
    return slot.has_value() && find_index(element, input.loops[*slot].vertices.size()).has_value();
}

bool is_held_selection(solve_input const& input, selection const& chosen)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(chosen))
    {
        return find_index(std::get<skeleton_solver::loop_index>(chosen).value, input.loops.size()).has_value();
    }
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        loop_vertex const vertex = std::get<loop_vertex>(chosen);
        return is_held_element(input, vertex.loop, vertex.vertex.value);
    }
    if (std::holds_alternative<loop_edge>(chosen))
    {
        loop_edge const edge = std::get<loop_edge>(chosen);
        return is_held_element(input, edge.loop, edge.edge.value);
    }
    return false;
}

bool names_loop(selection const& chosen, skeleton_solver::loop_index loop)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(chosen))
    {
        return std::get<skeleton_solver::loop_index>(chosen) == loop;
    }
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        return std::get<loop_vertex>(chosen).loop == loop;
    }
    return std::holds_alternative<loop_edge>(chosen) && std::get<loop_edge>(chosen).loop == loop;
}

bool is_deleted_by(selection const& chosen, edit const& change)
{
    if (std::holds_alternative<delete_vertex>(change))
    {
        loop_vertex const deleted = std::get<delete_vertex>(change).vertex;
        return std::holds_alternative<loop_vertex>(chosen) && std::get<loop_vertex>(chosen).loop == deleted.loop
               && std::get<loop_vertex>(chosen).vertex == deleted.vertex;
    }
    return std::holds_alternative<delete_hole>(change) && names_loop(chosen, std::get<delete_hole>(change).loop);
}

selection get_inserted_vertex(insert_vertex change)
{
    return loop_vertex{.loop = change.edge.loop,
                       .vertex = skeleton_solver::input_vertex_index{change.edge.edge.value + 1}};
}
}
