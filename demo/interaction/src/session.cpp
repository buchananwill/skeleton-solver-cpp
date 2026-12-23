#include "kept_selection.h"
#include "record_differences.h"
#include "replay_source.h"

#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <utility>
#include <variant>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] bool has_same_text(solve_input const& left, solve_input const& right);
// The selection as it stood before the preview, which is the committed input's.
[[nodiscard]] selection get_selection_before_preview(session const& shown);
// A session with this one state of input, before any request of a solve.
[[nodiscard]] session make_session_of(solve_input const& input,
                                      std::optional<skeleton_solver_oracle::case_record> opened);
// Selects what still stands of the followed selection, makes the next update ask for the input as shown, and drops what
// was compared with the outcome of the one before (worker 12).
void record_input_change(session& changed, selection followed);
}

session make_session(solve_input const& input)
{
    return detail::make_session_of(input, std::nullopt);
}

session make_replay_session(skeleton_solver_oracle::case_record const& record)
{
    return detail::make_session_of(make_solve_input(record.input), record);
}

std::variant<session, source_failure> open_session(std::string const& path)
{
    std::variant<parsed_case, source_failure> read = read_case_file(path);
    if (std::holds_alternative<source_failure>(read))
    {
        return std::get<source_failure>(std::move(read));
    }
    parsed_case const& parsed = std::get<parsed_case>(read);
    if (parsed.ending == case_ending::input_only)
    {
        return make_session(parsed.input);
    }
    std::variant<skeleton_solver_oracle::case_record, source_failure> recorded = read_replay_case(path);
    if (std::holds_alternative<source_failure>(recorded))
    {
        return std::get<source_failure>(std::move(recorded));
    }
    return make_replay_session(std::get<skeleton_solver_oracle::case_record>(recorded));
}

solve_input const& get_input(session const& shown)
{
    return shown.preview ? *shown.preview : shown.history.get_current();
}

void make_edit(session& changed, edit change)
{
    std::optional<solve_input> edited = apply_edit(changed.history.get_current(), change);
    if (!edited)
    {
        return;
    }
    cancel_preview(changed);
    if (detail::has_same_text(changed.history.get_current(), *edited))
    {
        return;
    }
    selection const followed = detail::follow_edit(changed.selected, change, *edited);
    changed.history.commit(std::move(*edited), change);
    detail::record_input_change(changed, followed);
}

void preview_edit(session& changed, edit change)
{
    std::optional<solve_input> edited = apply_edit(changed.history.get_current(), change);
    if (!edited)
    {
        return;
    }
    bool const is_changed = !detail::has_same_text(get_input(changed), *edited);
    selection const followed = detail::follow_edit(detail::get_selection_before_preview(changed), change, *edited);
    changed.preview = std::move(edited);
    changed.previewed = change;
    // The case is edited from here, whether or not its text changed, so nothing is listed against its record (demo 11
    // and 12).
    changed.differences.clear();
    if (is_changed)
    {
        detail::record_input_change(changed, followed);
    }
    else
    {
        changed.selected = followed;
    }
}

void commit_preview(session& changed)
{
    if (!changed.preview)
    {
        return;
    }
    bool const is_edit_unknown = !changed.previewed.has_value();
    if (is_edit_unknown || detail::has_same_text(changed.history.get_current(), *changed.preview))
    {
        cancel_preview(changed);
        return;
    }
    solve_input committing = std::move(*changed.preview);
    edit const made = *changed.previewed;
    changed.preview.reset();
    changed.previewed.reset();
    changed.history.commit(std::move(committing), made);
}

void cancel_preview(session& changed)
{
    if (!changed.preview)
    {
        return;
    }
    bool const is_changed = !detail::has_same_text(*changed.preview, changed.history.get_current());
    selection const restored = detail::get_selection_before_preview(changed);
    changed.preview.reset();
    changed.previewed.reset();
    if (is_changed)
    {
        detail::record_input_change(changed, restored);
    }
    else
    {
        // An outcome that arrived during the preview is still current and was not compared then (demo 11 and 12).
        changed.selected = restored;
        changed.differences = detail::find_record_differences(changed);
    }
}

void undo_edit(session& changed)
{
    cancel_preview(changed);
    std::optional<edit> const taken_back = changed.history.undo();
    if (!taken_back)
    {
        return;
    }
    detail::record_input_change(changed,
                                detail::follow_edit_back(changed.selected, *taken_back, changed.history.get_current()));
}

void redo_edit(session& changed)
{
    cancel_preview(changed);
    std::optional<edit> const made_again = changed.history.redo();
    if (!made_again)
    {
        return;
    }
    detail::record_input_change(changed,
                                detail::follow_edit(changed.selected, *made_again, changed.history.get_current()));
}

namespace detail
{
session make_session_of(solve_input const& input, std::optional<skeleton_solver_oracle::case_record> opened)
{
    return {.history = edit_history{input},
            .preview = std::nullopt,
            .previewed = std::nullopt,
            .opened = std::move(opened),
            .first = std::nullopt,
            .requested = std::nullopt,
            .solved = std::nullopt,
            .differences = {},
            .origin = shown_origin::solved,
            .step = std::nullopt,
            .selected = selection{}};
}

void record_input_change(session& changed, selection followed)
{
    changed.selected = drop_graph_selection(followed);
    changed.requested.reset();
    changed.differences.clear();
}

bool has_same_text(solve_input const& left, solve_input const& right)
{
    return format_solve_input(left) == format_solve_input(right);
}

selection get_selection_before_preview(session const& shown)
{
    if (!shown.preview)
    {
        return shown.selected;
    }
    return shown.previewed ? follow_edit_back(shown.selected, *shown.previewed, shown.history.get_current())
                           : selection{};
}
}
}
