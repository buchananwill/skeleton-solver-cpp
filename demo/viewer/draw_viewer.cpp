#include "panels.h"
#include "style_scale.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <imgui.h>
#include <skeleton_solver_demo/live_solve.h>

namespace skeleton_solver_demo::detail
{
enum class column : ImGuiID { cases = 1, canvas, report };

// The step bar and the view buttons.
inline constexpr float rows_below_canvas = 2;

void draw_column(viewer_state& state, column which, float width);
void draw_column_contents(viewer_state& state, column which);
void draw_canvas_column(viewer_state& state);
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
        draw_canvas_column(state);
        break;
    case column::report:
        draw_report_panel(state);
        draw_inspection_panel(state);
        break;
    }
}

void draw_canvas_column(viewer_state& state)
{
    draw_canvas_panel(state, pixel_length{rows_below_canvas * ImGui::GetFrameHeightWithSpacing()});
    draw_step_bar(state);
    draw_view_buttons(state);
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
    update_solve(state.current, state.worker);
}
}
