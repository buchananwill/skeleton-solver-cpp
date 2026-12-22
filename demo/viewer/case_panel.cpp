#include "panel_widgets.h"
#include "panels.h"
#include "replay_source.h"
#include "viewer_state.h"

#include <cfloat>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
// A guess: the spec gives the list no height, and none is measured.
inline constexpr float case_list_rows = 12;

// The session that replaces the shown one, how the camera frames it, and the roster its list entry gave it.
struct opened_input
{
    session shown;
    opening_kind kind{};
    skeleton_solver_oracle::case_roster listed{};
};

[[nodiscard]] std::string make_case_row(skeleton_solver_oracle::index_entry const& entry);
[[nodiscard]] std::optional<skeleton_solver_oracle::index_entry>
draw_case_rows(std::vector<skeleton_solver_oracle::index_entry> const& entries, case_filter_text const& filter);
void draw_case_list(viewer_state& state);
void draw_file_fields(viewer_state& state);
void replace_session(viewer_state& state, opened_input const& opened);
void open_file(viewer_state& state, std::string const& path, skeleton_solver_oracle::case_roster listed);
void save_input(viewer_state& state);

void draw_case_panel(viewer_state& state)
{
    draw_case_list(state);
    draw_file_fields(state);
}

std::string make_case_row(skeleton_solver_oracle::index_entry const& entry)
{
    std::string const id = skeleton_solver_oracle::make_case_id(entry);
    switch (entry.roster)
    {
    case skeleton_solver_oracle::case_roster::none:
        return id;
    case skeleton_solver_oracle::case_roster::clean:
        return id + "  clean";
    case skeleton_solver_oracle::case_roster::known_defect:
        return id + "  known_defect";
    }
    return id;
}

// The entry whose row is pressed, among the rows that hold the filter's text.
std::optional<skeleton_solver_oracle::index_entry>
draw_case_rows(std::vector<skeleton_solver_oracle::index_entry> const& entries, case_filter_text const& filter)
{
    std::optional<skeleton_solver_oracle::index_entry> pressed;
    ImVec2 const size{-FLT_MIN, case_list_rows * ImGui::GetTextLineHeightWithSpacing()};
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
    if (std::optional<std::string> const typed =
            draw_live_field(field_label{"filter"}, field_text{state.fields.filter.value}))
    {
        state.fields.filter = case_filter_text{*typed};
    }
    std::optional<skeleton_solver_oracle::index_entry> const pressed = draw_case_rows(entries, state.fields.filter);
    if (pressed)
    {
        std::string const path =
            std::string{SKELETON_SOLVER_ORACLE_DIRECTORY} + "/" + skeleton_solver_oracle::make_case_path(*pressed);
        open_file(state, path, pressed->roster);
    }
}

void draw_file_fields(viewer_state& state)
{
    ImGui::SeparatorText("files");
    if (ImGui::Button("new"))
    {
        replace_session(state, {.shown = make_session(make_starting_input()),
                                .kind = opening_kind::starting_input,
                                .listed = skeleton_solver_oracle::case_roster::none});
    }
    if (std::optional<std::string> const typed =
            draw_live_field(field_label{"open path"}, field_text{state.fields.open.value}))
    {
        state.fields.open = open_path_text{*typed};
    }
    if (ImGui::Button("open"))
    {
        open_file(state, state.fields.open.value, skeleton_solver_oracle::case_roster::none);
    }
    if (std::optional<std::string> const typed =
            draw_live_field(field_label{"save path"}, field_text{state.fields.save.value}))
    {
        state.fields.save = save_path_text{*typed};
    }
    if (ImGui::Button("save"))
    {
        save_input(state);
    }
    draw_wrapped_text(state.message.value);
}

void replace_session(viewer_state& state, opened_input const& opened)
{
    state.current = opened.shown;
    state.camera = opened.kind;
    state.listed = opened.listed;
    state.message = viewer_message{};
}

// A file that does not open leaves the session as it was and shows why.
void open_file(viewer_state& state, std::string const& path, skeleton_solver_oracle::case_roster listed)
{
    std::variant<session, source_failure> const read = open_session(path);
    if (std::holds_alternative<source_failure>(read))
    {
        state.message = viewer_message{std::get<source_failure>(read).message};
        return;
    }
    replace_session(state, {.shown = std::get<session>(read), .kind = opening_kind::opened_case, .listed = listed});
}

void save_input(viewer_state& state)
{
    std::string const path = state.fields.save.value;
    std::optional<source_failure> const failed = write_solve_input(path, get_input(state.current));
    state.message = viewer_message{failed ? failed->message : "saved " + path};
}
}
