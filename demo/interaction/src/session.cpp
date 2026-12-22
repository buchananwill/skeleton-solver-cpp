#include "kept_selection.h"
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
// Makes the next update ask for the input as shown, and drops what was compared with the outcome of the one before
// (worker 12).
void forget_request(session& changed);
}

session make_session(solve_input const& input)
{
    return {.history = edit_history{input},
            .preview = std::nullopt,
            .previewed = std::nullopt,
            .opened = std::nullopt,
            .first = std::nullopt,
            .requested = std::nullopt,
            .solved = std::nullopt,
            .differences = {},
            .origin = shown_origin::solved,
            .step = std::nullopt,
            .selected = selection{}};
}

session make_replay_session(skeleton_solver_oracle::case_record const& record)
{
    return {.history = edit_history{make_solve_input(record.input)},
            .preview = std::nullopt,
            .previewed = std::nullopt,
            .opened = record,
            .first = std::nullopt,
            .requested = std::nullopt,
            .solved = std::nullopt,
            .differences = {},
            .origin = shown_origin::solved,
            .step = std::nullopt,
            .selected = selection{}};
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
    changed.selected = detail::drop_graph_selection(followed);
    detail::forget_request(changed);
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
    changed.selected = is_changed ? detail::drop_graph_selection(followed) : followed;
    changed.preview = std::move(edited);
    changed.previewed = change;
    if (is_changed)
    {
        detail::forget_request(changed);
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
    changed.selected = is_changed ? detail::drop_graph_selection(restored) : restored;
    if (is_changed)
    {
        detail::forget_request(changed);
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
    changed.selected = detail::drop_graph_selection(
        detail::follow_edit_back(changed.selected, *taken_back, changed.history.get_current()));
    detail::forget_request(changed);
}

void redo_edit(session& changed)
{
    cancel_preview(changed);
    std::optional<edit> const made_again = changed.history.redo();
    if (!made_again)
    {
        return;
    }
    changed.selected =
        detail::drop_graph_selection(detail::follow_edit(changed.selected, *made_again, changed.history.get_current()));
    detail::forget_request(changed);
}

namespace detail
{
void forget_request(session& changed)
{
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
