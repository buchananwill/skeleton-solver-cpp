#include "panels.h"
#include "style_scale.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <imgui.h>

namespace skeleton_solver_demo::detail
{
enum class column : ImGuiID { cases = 1, canvas, report };

void draw_column(viewer_state& state, column which, float width);
void draw_column_contents(viewer_state& state, column which);
void draw_columns(viewer_state& state);

void draw_column(viewer_state& state, column which, float width)
{
    ImGui::BeginChild(static_cast<ImGuiID>(which), ImVec2{width, 0}, ImGuiChildFlags_Borders);
    draw_column_contents(state, which);
    ImGui::EndChild();
}

void draw_column_contents(viewer_state& state, column which)
{
    switch (which)
    {
    case column::cases:
        draw_case_panel(state);
        draw_input_panel(state);
        draw_edit_buttons(state);
        break;
    case column::canvas:
        draw_canvas_panel(state);
        draw_step_bar(state);
        draw_view_buttons(state);
        break;
    case column::report:
        draw_report_panel(state);
        draw_inspection_panel(state);
        break;
    }
}

void draw_columns(viewer_state& state)
{
    ImGuiStyle const& style = ImGui::GetStyle();
    column_widths const widths =
        split_columns(pixel_length{ImGui::GetContentRegionAvail().x - (2 * style.ItemSpacing.x)},
                      canvas_padding{2 * style.WindowPadding.x}, get_style_scale());
    draw_column(state, column::cases, widths.side.value);
    ImGui::SameLine();
    draw_column(state, column::canvas, widths.canvas.value);
    ImGui::SameLine();
    draw_column(state, column::report, widths.side.value);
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
