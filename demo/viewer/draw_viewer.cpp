#include "panels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <algorithm>
#include <imgui.h>

namespace skeleton_solver_demo::detail
{
enum class column : ImGuiID { cases = 1, canvas, report };

struct column_widths
{
    float side;
    float canvas;
};

[[nodiscard]] column_widths split_columns(float available, float scale);
void draw_column(column which, float width);
void draw_columns();

// The side columns narrow to their least before the canvas gives up any of its extent (viewer 34).
column_widths split_columns(float available, float scale)
{
    float const side = std::clamp((available - (canvas_extent * scale)) / 2, narrowest_side_column * scale,
                                  widest_side_column * scale);
    return column_widths{.side = side, .canvas = available - (2 * side)};
}

void draw_column(column which, float width)
{
    ImGui::BeginChild(static_cast<ImGuiID>(which), ImVec2{width, 0}, ImGuiChildFlags_Borders);
    ImGui::EndChild();
}

void draw_columns()
{
    // The backend's display scale is the style's, so no scale is kept beside it.
    float const scale = ImGui::GetStyle().FontScaleDpi;
    float const spacing = ImGui::GetStyle().ItemSpacing.x;
    column_widths const widths = split_columns(ImGui::GetContentRegionAvail().x - (2 * spacing), scale);
    draw_column(column::cases, widths.side);
    ImGui::SameLine();
    draw_column(column::canvas, widths.canvas);
    ImGui::SameLine();
    draw_column(column::report, widths.side);
}

void draw_viewer(viewer_state&)
{
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->WorkPos);
    ImGui::SetNextWindowSize(ImGui::GetMainViewport()->WorkSize);
    ImGuiWindowFlags const flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
                                   | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    if (ImGui::Begin("skeleton viewer", nullptr, flags))
    {
        draw_columns();
    }
    ImGui::End();
}
}
