#include "canvas_parts.h"
#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<skeleton_solver::loop_index> find_selected_loop(selection const& chosen);

std::optional<canvas_view> get_canvas_view(viewer_state const& state)
{
    if (!std::holds_alternative<camera>(state.camera))
    {
        return std::nullopt;
    }
    return canvas_view{.size = state.canvas, .camera = std::get<camera>(state.camera)};
}

void end_drag(viewer_state& state)
{
    if (state.drag)
    {
        cancel_preview(state.current);
        state.drag.reset();
    }
}

std::optional<delete_vertex> find_vertex_deletion(session const& shown)
{
    if (!std::holds_alternative<loop_vertex>(shown.selected))
    {
        return std::nullopt;
    }
    return delete_vertex{.vertex = std::get<loop_vertex>(shown.selected)};
}

bool can_delete_vertex(session const& shown)
{
    std::optional<delete_vertex> const deletion = find_vertex_deletion(shown);
    return deletion.has_value() && apply_edit(get_input(shown), *deletion).has_value();
}

void delete_selected_vertex(viewer_state& state)
{
    end_drag(state);
    if (std::optional<delete_vertex> const deletion = find_vertex_deletion(state.current))
    {
        make_edit(state.current, *deletion);
    }
}

void delete_selected_hole(viewer_state& state)
{
    end_drag(state);
    if (std::optional<skeleton_solver::loop_index> const loop = find_selected_loop(state.current.selected))
    {
        make_edit(state.current, delete_hole{.loop = *loop}); // loop 0 is refused
    }
}

void undo_change(viewer_state& state)
{
    end_drag(state);
    undo_edit(state.current);
}

void redo_change(viewer_state& state)
{
    end_drag(state);
    redo_edit(state.current);
}

void fit_shape(viewer_state& state)
{
    if (std::optional<camera> const fitted = fit_camera(get_input(state.current), state.canvas))
    {
        state.camera = *fitted;
    }
}

void show_unit_size(viewer_state& state)
{
    state.camera = make_unit_camera(get_input(state.current));
}

std::optional<skeleton_solver::loop_index> find_selected_loop(selection const& chosen)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(chosen))
    {
        return std::get<skeleton_solver::loop_index>(chosen);
    }
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        return std::get<loop_vertex>(chosen).loop;
    }
    if (std::holds_alternative<loop_edge>(chosen))
    {
        return std::get<loop_edge>(chosen).loop;
    }
    return std::nullopt;
}
}
