#include "outcome_switches.h"

#include "step_positions.h"

#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/session.h>

namespace skeleton_solver_demo::detail
{
void draw_origin_switch(session& changed);
void draw_failed_step_button(session& changed);

void draw_outcome_switches(session& changed)
{
    draw_origin_switch(changed);
    draw_failed_step_button(changed);
}

void draw_origin_switch(session& changed)
{
    ImGui::BeginDisabled(!is_unedited_case(changed));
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

void draw_failed_step_button(session& changed)
{
    std::optional<failed_step> const jump =
        find_failed_step(find_first_failed_snapshot(changed), get_snapshot_count(changed));
    ImGui::BeginDisabled(!jump.has_value());
    bool const is_pressed = ImGui::Button("first failed step");
    if (is_pressed && jump)
    {
        show_step(changed, jump->value);
    }
    ImGui::EndDisabled();
}
}
