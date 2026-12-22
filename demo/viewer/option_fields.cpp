#include "option_fields.h"

#include "panel_widgets.h"

#include <skeleton_solver/winding_policy.h>

#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>

namespace skeleton_solver_demo::detail
{
template <typename Change, typename Floor>
void draw_floor_field(session& changed, field_label const& label, std::optional<Floor> held);
void draw_floor_fields(session& changed);
void draw_winding_choice(session& changed);

void draw_option_fields(session& changed)
{
    ImGui::SeparatorText("options");
    draw_floor_fields(changed);
    draw_winding_choice(changed);
}

template <typename Change, typename Floor>
void draw_floor_field(session& changed, field_label const& label, std::optional<Floor> held)
{
    field_text const shown{held ? format_number(held->value) : std::string{}};
    std::optional<std::string> const entered = draw_entered_field(label, shown);
    if (!entered)
    {
        return;
    }
    if (std::optional<entered_floor> const floor = parse_floor(*entered))
    {
        make_edit(changed, Change{.value = floor->value ? std::optional{Floor{*floor->value}} : std::nullopt});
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
}
