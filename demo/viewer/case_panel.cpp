#include "case_files.h"
#include "panel_widgets.h"
#include "panels.h"
#include "replay_source.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <cfloat>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/roster_name.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
inline constexpr float fill_width = -FLT_MIN; // Dear ImGui's width for all that is left

[[nodiscard]] std::string make_case_row(skeleton_solver_oracle::index_entry const& entry);
[[nodiscard]] std::optional<skeleton_solver_oracle::index_entry>
draw_case_rows(std::vector<skeleton_solver_oracle::index_entry> const& entries, case_filter_text const& filter);
void draw_case_list(viewer_state& state);
void draw_file_fields(viewer_state& state);

void draw_case_panel(viewer_state& state)
{
    draw_case_list(state);
    draw_file_fields(state);
}

std::string make_case_row(skeleton_solver_oracle::index_entry const& entry)
{
    std::string const id = skeleton_solver_oracle::make_case_id(entry);
    if (entry.roster == skeleton_solver_oracle::case_roster::none)
    {
        return id;
    }
    return id + "  " + std::string{skeleton_solver_oracle::spell(entry.roster)};
}

// The entry whose row is pressed, among the rows that hold the filter's text.
std::optional<skeleton_solver_oracle::index_entry>
draw_case_rows(std::vector<skeleton_solver_oracle::index_entry> const& entries, case_filter_text const& filter)
{
    std::optional<skeleton_solver_oracle::index_entry> pressed;
    ImVec2 const size{fill_width, guessed_case_list_rows * ImGui::GetTextLineHeightWithSpacing()};
    if (!ImGui::BeginListBox("##cases", size))
    {
        return pressed;
    }
    for (skeleton_solver_oracle::index_entry const& entry : entries)
    {
        std::string const row = make_case_row(entry);
        bool const is_kept = row.find(filter.value) != std::string::npos;
        if (is_kept && ImGui::Selectable(row.c_str()))
        {
            pressed = entry;
        }
    }
    ImGui::EndListBox();
    return pressed;
}

void draw_case_list(viewer_state& state)
{
    ImGui::SeparatorText("cases");
    if (std::holds_alternative<source_failure>(state.cases))
    {
        draw_wrapped_text("no case list: " + std::get<source_failure>(state.cases).message);
        return;
    }
    auto const& entries = std::get<std::vector<skeleton_solver_oracle::index_entry>>(state.cases);
    if (entries.empty())
    {
        draw_wrapped_text("no case list");
        return;
    }
    draw_bound_field(field_label{"filter"}, state.fields.filter.value);
    std::optional<skeleton_solver_oracle::index_entry> const pressed = draw_case_rows(entries, state.fields.filter);
    if (pressed)
    {
        open_file(state, make_replay_case_path(SKELETON_SOLVER_ORACLE_DIRECTORY, *pressed), pressed->roster);
    }
}

void draw_file_fields(viewer_state& state)
{
    ImGui::SeparatorText("files");
    if (ImGui::Button("new"))
    {
        replace_session(state, make_starting_opened());
    }
    draw_bound_field(field_label{"open path"}, state.fields.open.value);
    if (ImGui::Button("open"))
    {
        open_file(state, state.fields.open.value, skeleton_solver_oracle::case_roster::none);
    }
    draw_bound_field(field_label{"save path"}, state.fields.save.value);
    if (ImGui::Button("save"))
    {
        save_input(state);
    }
    draw_wrapped_text(state.message.value);
}
}
