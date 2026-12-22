#include "option_fields.h"
#include "outcome_switches.h"
#include "panel_widgets.h"
#include "panels.h"
#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <string>
#include <variant>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<double> draw_number_field(field_label const& label, field_text const& shown);
void draw_selection_fields(session& changed);
void draw_vertex_fields(session& changed, loop_vertex chosen);
void draw_weight_field(session& changed, loop_edge chosen);
void draw_loop_buttons(session& changed);
template <typename Change>
void draw_loop_button(session& changed, field_label const& label, std::optional<skeleton_solver::loop_index> loop);

void draw_input_panel(viewer_state& state)
{
    ImGui::SeparatorText("input");
    draw_selection_fields(state.current);
    draw_loop_buttons(state.current);
    draw_option_fields(state.current);
    draw_outcome_switches(state.current);
}

// A number is taken only when entered, and only where the whole text is one (demo 27).
std::optional<double> draw_number_field(field_label const& label, field_text const& shown)
{
    std::optional<std::string> const entered = draw_entered_field(label, shown);
    return entered ? parse_number(*entered) : std::nullopt;
}

void draw_selection_fields(session& changed)
{
    selection const chosen = changed.selected;
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        draw_vertex_fields(changed, std::get<loop_vertex>(chosen));
    }
    else if (std::holds_alternative<loop_edge>(chosen))
    {
        draw_weight_field(changed, std::get<loop_edge>(chosen));
    }
}

void draw_vertex_fields(session& changed, loop_vertex chosen)
{
    std::optional<skeleton_solver::vector2> const position = find_vertex_position(get_input(changed), chosen);
    if (!position)
    {
        return;
    }
    if (std::optional<double> const x = draw_number_field(field_label{"x"}, field_text{format_number(position->x)}))
    {
        make_edit(changed, move_vertex{.vertex = chosen, .position = {.x = *x, .y = position->y}});
    }
    if (std::optional<double> const y = draw_number_field(field_label{"y"}, field_text{format_number(position->y)}))
    {
        make_edit(changed, move_vertex{.vertex = chosen, .position = {.x = position->x, .y = *y}});
    }
}

void draw_weight_field(session& changed, loop_edge chosen)
{
    if (!holds_edge(get_input(changed), chosen))
    {
        return;
    }
    std::optional<edge_weight> const held = find_weight(get_input(changed), chosen);
    field_text const shown{held ? format_number(held->value) : std::string{}};
    if (std::optional<double> const weight = draw_number_field(field_label{"weight"}, shown))
    {
        make_edit(changed, set_weight{.edge = chosen, .weight = edge_weight{*weight}});
    }
}

void draw_loop_buttons(session& changed)
{
    std::optional<skeleton_solver::loop_index> const loop = find_selected_loop(changed.selected);
    draw_loop_button<reverse_loop>(changed, field_label{"reverse loop"}, loop);
    draw_loop_button<clear_weights>(changed, field_label{"clear weights"}, loop);
    draw_loop_button<delete_hole>(changed, field_label{"delete hole"}, loop);
}

// Disabled with no selected loop, and where the input cannot take the edit.
template <typename Change>
void draw_loop_button(session& changed, field_label const& label, std::optional<skeleton_solver::loop_index> loop)
{
    std::optional<edit> const change = loop ? std::optional<edit>{Change{.loop = *loop}} : std::nullopt;
    bool const can_apply = change.has_value() && apply_edit(get_input(changed), *change).has_value();
    ImGui::BeginDisabled(!can_apply);
    if (ImGui::Button(label.value.c_str()) && change)
    {
        make_edit(changed, *change);
    }
    ImGui::EndDisabled();
}
}
