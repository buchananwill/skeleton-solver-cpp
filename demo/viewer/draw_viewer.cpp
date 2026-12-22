#include "panels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <imgui.h>

namespace skeleton_solver_demo::detail
{
enum class column : ImGuiID { cases = 1, canvas, report };

void begin_column(column which, float width);
void draw_columns(viewer_state& state);

display_scale get_style_scale()
{
    return display_scale{ImGui::GetStyle().FontScaleDpi};
}

// Every column is ended with ImGui::EndChild, whatever it draws.
void begin_column(column which, float width)
{
    ImGui::BeginChild(static_cast<ImGuiID>(which), ImVec2{width, 0}, ImGuiChildFlags_Borders);
}

void draw_columns(viewer_state& state)
{
    float const spacing = ImGui::GetStyle().ItemSpacing.x;
    column_widths const widths =
        split_columns(pixel_length{ImGui::GetContentRegionAvail().x - (2 * spacing)}, get_style_scale());
    begin_column(column::cases, widths.side.value);
    draw_edit_buttons(state);
    ImGui::EndChild();
    ImGui::SameLine();
    begin_column(column::canvas, widths.canvas.value);
    draw_canvas_panel(state);
    draw_step_bar(state);
    draw_view_buttons(state);
    ImGui::EndChild();
    ImGui::SameLine();
    begin_column(column::report, widths.side.value);
    ImGui::EndChild();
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
