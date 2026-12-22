#include "panels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <imgui.h>

namespace skeleton_solver_demo::detail
{
enum class column : ImGuiID { cases = 1, canvas, report };

[[nodiscard]] display_scale get_style_scale();
void draw_column(column which, float width);
void draw_columns();

display_scale get_style_scale()
{
    return display_scale{ImGui::GetStyle().FontScaleDpi};
}

void draw_column(column which, float width)
{
    ImGui::BeginChild(static_cast<ImGuiID>(which), ImVec2{width, 0}, ImGuiChildFlags_Borders);
    ImGui::EndChild();
}

void draw_columns()
{
    float const spacing = ImGui::GetStyle().ItemSpacing.x;
    column_widths const widths =
        split_columns(pixel_length{ImGui::GetContentRegionAvail().x - (2 * spacing)}, get_style_scale());
    draw_column(column::cases, widths.side.value);
    ImGui::SameLine();
    draw_column(column::canvas, widths.canvas.value);
    ImGui::SameLine();
    draw_column(column::report, widths.side.value);
}

void draw_viewer(viewer_state&)
{
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->WorkPos);
    ImGui::SetNextWindowSize(ImGui::GetMainViewport()->WorkSize);
    ImGuiWindowFlags const flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
                                   | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    if (ImGui::Begin(viewer_title.data(), nullptr, flags))
    {
        draw_columns();
    }
    ImGui::End();
}
}
