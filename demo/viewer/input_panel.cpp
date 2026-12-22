#include "panel_widgets.h"
#include "panels.h"
#include "step_positions.h"
#include "viewer_state.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <cstddef>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<skeleton_solver::vector2> find_vertex_position(solve_input const& input,
                                                                           loop_vertex chosen);
[[nodiscard]] std::optional<std::string> find_weight_text(solve_input const& input, loop_edge chosen);
[[nodiscard]] std::optional<skeleton_solver::loop_index> find_selected_loop(selection chosen);
[[nodiscard]] std::optional<double> draw_number_field(field_label const& label, field_text const& shown);
void draw_selection_fields(session& changed);
void draw_vertex_fields(session& changed, loop_vertex chosen);
void draw_weight_field(session& changed, loop_edge chosen);
void draw_loop_buttons(session& changed);
void draw_edit_button(session& changed, std::string const& label, edit change);
template <typename Change, typename Floor>
void draw_floor_field(session& changed, field_label const& label, std::optional<Floor> held);
void draw_floor_fields(session& changed);
void draw_winding_choice(session& changed);
void draw_origin_switch(session& changed);
[[nodiscard]] std::optional<std::size_t> find_first_failed_snapshot(session const& shown);
void draw_failed_step_button(session& changed);

void draw_input_panel(viewer_state& state)
{
    ImGui::SeparatorText("input");
    draw_selection_fields(state.current);
    draw_loop_buttons(state.current);
    ImGui::SeparatorText("options");
    draw_floor_fields(state.current);
    draw_winding_choice(state.current);
    draw_origin_switch(state.current);
    draw_failed_step_button(state.current);
}

std::optional<skeleton_solver::vector2> find_vertex_position(solve_input const& input, loop_vertex chosen)
{
    std::optional<std::size_t> const loop_at = find_index(chosen.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    std::vector<skeleton_solver::vector2> const& vertices = input.loops[*loop_at].vertices;
    std::optional<std::size_t> const at = find_index(chosen.vertex.value, vertices.size());
    return at ? std::optional{vertices[*at]} : std::nullopt;
}

// Empty where the loop holds no weight for each of its vertices, and nothing where the input has no such edge.
std::optional<std::string> find_weight_text(solve_input const& input, loop_edge chosen)
{
    std::optional<std::size_t> const loop_at = find_index(chosen.loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    input_loop const& held = input.loops[*loop_at];
    std::optional<std::size_t> const at = find_index(chosen.edge.value, held.vertices.size());
    if (!at)
    {
        return std::nullopt;
    }
    bool const has_each_weight = held.weights.size() == held.vertices.size();
    return has_each_weight ? format_number(held.weights[*at]) : std::string{};
}

std::optional<skeleton_solver::loop_index> find_selected_loop(selection chosen)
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
    std::optional<std::string> const shown = find_weight_text(get_input(changed), chosen);
    if (!shown)
    {
        return;
    }
    if (std::optional<double> const weight = draw_number_field(field_label{"weight"}, field_text{*shown}))
    {
        make_edit(changed, set_weight{.edge = chosen, .weight = edge_weight{*weight}});
    }
}

void draw_loop_buttons(session& changed)
{
    // No loop is numbered -1, so with no selected loop every button is disabled.
    skeleton_solver::loop_index const loop =
        find_selected_loop(changed.selected).value_or(skeleton_solver::loop_index{-1});
    draw_edit_button(changed, "reverse loop", reverse_loop{.loop = loop});
    draw_edit_button(changed, "clear weights", clear_weights{.loop = loop});
    draw_edit_button(changed, "delete hole", delete_hole{.loop = loop});
}

// Disabled where the input cannot take the edit.
void draw_edit_button(session& changed, std::string const& label, edit change)
{
    ImGui::BeginDisabled(!apply_edit(get_input(changed), change).has_value());
    if (ImGui::Button(label.c_str()))
    {
        make_edit(changed, change);
    }
    ImGui::EndDisabled();
}

// An entered empty text is no floor.
template <typename Change, typename Floor>
void draw_floor_field(session& changed, field_label const& label, std::optional<Floor> held)
{
    field_text const shown{held ? format_number(held->value) : std::string{}};
    std::optional<std::string> const entered = draw_entered_field(label, shown);
    if (!entered)
    {
        return;
    }
    if (entered->empty())
    {
        make_edit(changed, Change{.value = std::nullopt});
    }
    else if (std::optional<double> const number = parse_number(*entered))
    {
        make_edit(changed, Change{.value = Floor{*number}});
    }
}

void draw_floor_fields(session& changed)
{
    draw_floor_field<set_perceptual_floor>(changed, field_label{"perceptual floor"},
                                           get_input(changed).perceptual_floor);
    draw_floor_field<set_noise_floor>(changed, field_label{"noise floor"}, get_input(changed).noise_floor);
}

void draw_winding_choice(session& changed)
{
    skeleton_solver::winding_policy const winding = get_input(changed).winding;
    if (ImGui::RadioButton("normalise", winding == skeleton_solver::winding_policy::normalise))
    {
        make_edit(changed, set_winding{.value = skeleton_solver::winding_policy::normalise});
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("as given", winding == skeleton_solver::winding_policy::as_given))
    {
        make_edit(changed, set_winding{.value = skeleton_solver::winding_policy::as_given});
    }
}

// The session refuses the record of an edited case, so only a session with no opened case is disabled here.
void draw_origin_switch(session& changed)
{
    ImGui::BeginDisabled(!changed.opened.has_value());
    if (ImGui::RadioButton("solved", get_shown_origin(changed) == shown_origin::solved))
    {
        show_origin(changed, shown_origin::solved);
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("recorded", get_shown_origin(changed) == shown_origin::recorded))
    {
        show_origin(changed, shown_origin::recorded);
    }
    ImGui::EndDisabled();
}

// Nothing for a refusal, no shown outcome or a solve in which no snapshot failed.
std::optional<std::size_t> find_first_failed_snapshot(session const& shown)
{
    shown_outcome const outcome = get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome->get()))
    {
        return std::nullopt;
    }
    return std::get<skeleton_solver::stepped_solve_result>(outcome->get()).first_failed_snapshot;
}

void draw_failed_step_button(session& changed)
{
    std::optional<snapshot_index> const step =
        find_failed_step(find_first_failed_snapshot(changed), get_snapshot_count(changed));
    ImGui::BeginDisabled(!step.has_value());
    if (ImGui::Button("first failed step") && step)
    {
        show_step(changed, *step);
    }
    ImGui::EndDisabled();
}
}
