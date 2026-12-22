#include "file_checks.h"

#include "case_files.h"
#include "viewer_state.h"

#include <filesystem>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <system_error>
#include <variant>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::case_list;
using skeleton_solver_demo::hole_placement;
using skeleton_solver_demo::make_starting_opened;
using skeleton_solver_demo::make_viewer_state;
using skeleton_solver_demo::opening_kind;
using skeleton_solver_demo::replace_session;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::vertex_drag;
using skeleton_solver_demo::viewer_state;
using skeleton_solver_demo::detail::open_file;
using skeleton_solver_demo::detail::save_input;
using skeleton_solver_oracle::case_roster;

[[nodiscard]] viewer_state make_starting_state();
[[nodiscard]] bool is_framed_as(viewer_state const& state, opening_kind kind);
[[nodiscard]] std::optional<source_failure> find_failed_open_row(std::string const& case_file);
[[nodiscard]] std::optional<source_failure> find_failed_roster_row(std::string const& case_file);
[[nodiscard]] std::optional<source_failure> find_failed_pending_gesture_row();
[[nodiscard]] std::optional<source_failure> find_failed_empty_save_row();
[[nodiscard]] std::optional<source_failure> find_failed_named_save_row(std::string const& png_file);

viewer_state make_starting_state()
{
    skeleton_solver_demo::opened_input const start = make_starting_opened();
    return make_viewer_state(start.shown, start.kind, case_list{});
}

bool is_framed_as(viewer_state const& state, opening_kind kind)
{
    return std::holds_alternative<opening_kind>(state.camera) && std::get<opening_kind>(state.camera) == kind;
}

std::optional<source_failure> find_failed_open_row(std::string const& case_file)
{
    viewer_state state = make_starting_state();
    std::string const before = format_solve_input(get_input(state.current));
    open_file(state, case_file + ".absent", case_roster::known_defect);
    bool const is_kept = format_solve_input(get_input(state.current)) == before && !state.current.opened.has_value()
                         && state.listed == case_roster::none && is_framed_as(state, opening_kind::starting_input);
    if (!is_kept || state.message.value.empty())
    {
        return source_failure{.message = "a failed open changed the session or gave no message"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_roster_row(std::string const& case_file)
{
    viewer_state state = make_starting_state();
    open_file(state, case_file, case_roster::known_defect);
    bool const is_opened = state.current.opened.has_value() && state.listed == case_roster::known_defect
                           && is_framed_as(state, opening_kind::opened_case) && state.message.value.empty();
    if (!is_opened)
    {
        return source_failure{.message = "an opened case did not take its list roster"};
    }
    replace_session(state, make_starting_opened());
    bool const is_new = !state.current.opened.has_value() && state.listed == case_roster::none
                        && is_framed_as(state, opening_kind::starting_input);
    if (!is_new)
    {
        return source_failure{.message = "new kept something of the case before it"};
    }
    return std::nullopt;
}

// A drag and an armed placement are of the session they began in.
std::optional<source_failure> find_failed_pending_gesture_row()
{
    viewer_state state = make_starting_state();
    state.drag = vertex_drag{};
    state.placement = hole_placement::armed;
    replace_session(state, make_starting_opened());
    if (state.drag.has_value() || state.placement != hole_placement::idle)
    {
        return source_failure{.message = "a new session kept a pending drag or an armed placement"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_empty_save_row()
{
    viewer_state state = make_starting_state();
    save_input(state);
    if (state.message.value != "no save path")
    {
        return source_failure{.message = "an empty save path gave: " + state.message.value};
    }
    return std::nullopt;
}

// The name is not ASCII, and the field holds it as UTF-8, so the file it names must be the file made.
std::optional<source_failure> find_failed_named_save_row(std::string const& png_file)
{
    std::filesystem::path const directory = std::filesystem::path{png_file}.replace_filename("");
    // Escaped, since cl without /utf-8 reads a source file in the system's code page.
    std::filesystem::path const expected = directory / std::filesystem::path{u8"saved-\u00E9.case"};
    std::error_code ignored;
    std::filesystem::remove(expected, ignored);
    viewer_state state = make_starting_state();
    state.fields.save.value = directory.string() + "saved-\xC3\xA9.case";
    save_input(state);
    if (!std::filesystem::exists(expected, ignored))
    {
        return source_failure{.message = "a non-ASCII save path made no file of that name: " + state.message.value};
    }
    open_file(state, state.fields.save.value, case_roster::none);
    if (!state.message.value.empty())
    {
        return source_failure{.message = "a non-ASCII open path did not open: " + state.message.value};
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_file_row(std::string const& case_file, std::string const& png_file)
{
    if (std::optional<source_failure> failed = find_failed_open_row(case_file))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_roster_row(case_file))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_empty_save_row())
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_pending_gesture_row())
    {
        return failed;
    }
    return find_failed_named_save_row(png_file);
}
}
