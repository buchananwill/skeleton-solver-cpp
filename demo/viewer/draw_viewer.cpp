#include "panels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <imgui.h>

namespace skeleton_solver_demo::detail
{
enum class column : ImGuiID { cases = 1, canvas, report };

[[nodiscard]] display_scale get_style_scale();
void draw_column(column which, float width);
void draw_panel_column(viewer_state& state, column which, float width);
void draw_columns(viewer_state& state);

display_scale get_style_scale()
{
    return display_scale{ImGui::GetStyle().FontScaleDpi};
}

void draw_column(column which, float width)
{
    ImGui::BeginChild(static_cast<ImGuiID>(which), ImVec2{width, 0}, ImGuiChildFlags_Borders);
    ImGui::EndChild();
}

void draw_panel_column(viewer_state& state, column which, float width)
{
    ImGui::BeginChild(static_cast<ImGuiID>(which), ImVec2{width, 0}, ImGuiChildFlags_Borders);
    switch (which)
    {
    case column::cases:
        draw_case_panel(state);
        draw_input_panel(state);
        break;
    case column::report:
        draw_report_panel(state);
        ImGui::Separator();
        draw_inspection_panel(state);
        break;
    case column::canvas:
        break;
    }
    ImGui::EndChild();
}

void draw_columns(viewer_state& state)
{
    float const spacing = ImGui::GetStyle().ItemSpacing.x;
    column_widths const widths =
        split_columns(pixel_length{ImGui::GetContentRegionAvail().x - (2 * spacing)}, get_style_scale());
    draw_panel_column(state, column::cases, widths.side.value);
    ImGui::SameLine();
    draw_column(column::canvas, widths.canvas.value);
    ImGui::SameLine();
    draw_panel_column(state, column::report, widths.side.value);
}

void draw_viewer(viewer_state& state)
{
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->WorkPos);
    ImGui::SetNextWindowSize(ImGui::GetMainViewport()->WorkSize);
    ImGuiWindowFlags const flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
                                   | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    if (ImGui::Begin(viewer_title.data(), nullptr, flags))
    {
        draw_columns(state);
    }
    ImGui::End();
}
}
