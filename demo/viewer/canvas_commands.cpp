#include "canvas_commands.h"

#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/input_selection.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<edit> find_vertex_deletion(session const& shown);
[[nodiscard]] std::optional<edit> find_hole_deletion(session const& shown);
[[nodiscard]] bool is_taken(session const& shown, edit change);
void commit_edit(viewer_state& state, edit change);

void adopt_camera(viewer_state& state, std::optional<camera> found)
{
    if (found)
    {
        state.camera = *found;
    }
}

void end_drag(viewer_state& state)
{
    if (state.drag)
    {
        cancel_preview(state.current);
        state.drag.reset();
    }
}

bool can_delete_vertex(session const& shown)
{
    std::optional<edit> const deletion = find_vertex_deletion(shown);
    return deletion.has_value() && is_taken(shown, *deletion);
}

void delete_selected_vertex(viewer_state& state)
{
    if (std::optional<edit> const deletion = find_vertex_deletion(state.current))
    {
        commit_edit(state, *deletion);
    }
}

void delete_selected_hole(viewer_state& state)
{
    if (std::optional<edit> const deletion = find_hole_deletion(state.current))
    {
        commit_edit(state, *deletion);
    }
}

bool place_hole(viewer_state& state, canvas_view view, canvas_point pointer)
{
    std::optional<add_hole> const hole = make_hole_edit(state.current.history.get_current(), view, pointer);
    if (!hole)
    {
        return false;
    }
    commit_edit(state, *hole);
    return true;
}

void undo_change(viewer_state& state)
{
    if (!state.current.history.is_at_first_state())
    {
        end_drag(state);
        undo_edit(state.current);
    }
}

void redo_change(viewer_state& state)
{
    if (!state.current.history.is_at_last_state())
    {
        end_drag(state);
        redo_edit(state.current);
    }
}

void fit_shape(viewer_state& state)
{
    if (!state.drag)
    {
        adopt_camera(state, fit_camera(get_input(state.current), state.canvas));
    }
}

void show_unit_size(viewer_state& state)
{
    state.camera = make_unit_camera(get_input(state.current));
}

// The edit that Delete and its button make, or nothing where the selection is no input vertex.
std::optional<edit> find_vertex_deletion(session const& shown)
{
    selection const chosen = get_input_selection(shown);
    if (!std::holds_alternative<loop_vertex>(chosen))
    {
        return std::nullopt;
    }
    return delete_vertex{.vertex = std::get<loop_vertex>(chosen)};
}

// Of the hole that holds the selection; the edit of loop 0 is refused.
std::optional<edit> find_hole_deletion(session const& shown)
{
    std::optional<skeleton_solver::loop_index> const loop = find_selected_loop(get_input_selection(shown));
    if (!loop)
    {
        return std::nullopt;
    }
    return delete_hole{.loop = *loop};
}

bool is_taken(session const& shown, edit change)
{
    return apply_edit(shown.history.get_current(), change).has_value();
}

void commit_edit(viewer_state& state, edit change)
{
    if (is_taken(state.current, change))
    {
        end_drag(state);
        make_edit(state.current, change);
    }
}
}
