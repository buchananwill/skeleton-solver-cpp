#include "history_slot.h"
#include "kept_selection.h"
#include "replay_source.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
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
[[nodiscard]] solve_input const& get_committed(session const& shown);
[[nodiscard]] bool has_same_text(solve_input const& left, solve_input const& right);
// The edit that made the state after this one of the history, or nothing where the history holds none.
[[nodiscard]] std::optional<edit> find_made_edit(edit_history const& history, std::size_t slot);
// The selection where the history has moved over this edit, and nothing where it cannot tell what the edit moved.
[[nodiscard]] selection follow_made_edit(selection previous, std::optional<edit> made, solve_input const& edited);
[[nodiscard]] selection follow_made_edit_back(selection previous, std::optional<edit> made,
                                              solve_input const& original);
// The selection as it stood before the preview, which is the committed input's.
[[nodiscard]] selection get_selection_before_preview(session const& shown);
void append_state(session& changed, solve_input state, edit made);
}

session make_session(solve_input const& input)
{
    return {.history = {.states = {input}, .current = 0, .edits = {}},
            .preview = std::nullopt,
            .previewed = std::nullopt,
            .opened = std::nullopt,
            .origin = shown_origin::solved,
            .step = std::nullopt,
            .selected = selection{}};
}

session make_replay_session(skeleton_solver_oracle::case_record const& record)
{
    return {.history = {.states = {make_solve_input(record.input)}, .current = 0, .edits = {}},
            .preview = std::nullopt,
            .previewed = std::nullopt,
            .opened = record,
            .origin = shown_origin::recorded,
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
    return shown.preview ? *shown.preview : detail::get_committed(shown);
}

void make_edit(session& changed, edit change)
{
    std::optional<solve_input> edited = apply_edit(detail::get_committed(changed), change);
    if (!edited)
    {
        return;
    }
    cancel_preview(changed);
    if (detail::has_same_text(detail::get_committed(changed), *edited))
    {
        return;
    }
    selection const followed = detail::follow_edit(changed.selected, change, *edited);
    detail::append_state(changed, std::move(*edited), change);
    changed.selected = detail::drop_graph_selection(followed);
}

void preview_edit(session& changed, edit change)
{
    std::optional<solve_input> edited = apply_edit(detail::get_committed(changed), change);
    if (!edited)
    {
        return;
    }
    bool const is_changed = !detail::has_same_text(get_input(changed), *edited);
    selection const followed = detail::follow_edit(detail::get_selection_before_preview(changed), change, *edited);
    changed.selected = is_changed ? detail::drop_graph_selection(followed) : followed;
    changed.preview = std::move(edited);
    changed.previewed = change;
}

void commit_preview(session& changed)
{
    if (!changed.preview)
    {
        return;
    }
    bool const is_edit_unknown = !changed.previewed.has_value();
    if (is_edit_unknown || detail::has_same_text(detail::get_committed(changed), *changed.preview))
    {
        cancel_preview(changed);
        return;
    }
    solve_input committing = std::move(*changed.preview);
    edit const made = *changed.previewed;
    changed.preview.reset();
    changed.previewed.reset();
    detail::append_state(changed, std::move(committing), made);
}

void cancel_preview(session& changed)
{
    if (!changed.preview)
    {
        return;
    }
    bool const is_changed = !detail::has_same_text(*changed.preview, detail::get_committed(changed));
    selection const restored = detail::get_selection_before_preview(changed);
    changed.preview.reset();
    changed.previewed.reset();
    changed.selected = is_changed ? detail::drop_graph_selection(restored) : restored;
}

void undo_edit(session& changed)
{
    cancel_preview(changed);
    std::size_t const slot = detail::get_current_slot(changed.history);
    if (slot == 0)
    {
        return;
    }
    std::optional<edit> const made = detail::find_made_edit(changed.history, slot - 1);
    changed.history.current = slot - 1;
    changed.selected = detail::drop_graph_selection(
        detail::follow_made_edit_back(changed.selected, made, detail::get_committed(changed)));
}

void redo_edit(session& changed)
{
    cancel_preview(changed);
    std::size_t const slot = detail::get_current_slot(changed.history);
    if (slot + 1 >= changed.history.states.size())
    {
        return;
    }
    std::optional<edit> const made = detail::find_made_edit(changed.history, slot);
    changed.history.current = slot + 1;
    changed.selected =
        detail::drop_graph_selection(detail::follow_made_edit(changed.selected, made, detail::get_committed(changed)));
}

namespace detail
{
std::size_t get_current_slot(edit_history const& history)
{
    return (std::min)(history.current, history.states.size() - 1);
}

solve_input const& get_committed(session const& shown)
{
    return shown.history.states[get_current_slot(shown.history)];
}

bool has_same_text(solve_input const& left, solve_input const& right)
{
    return format_solve_input(left) == format_solve_input(right);
}

std::optional<edit> find_made_edit(edit_history const& history, std::size_t slot)
{
    if (slot >= history.edits.size())
    {
        return std::nullopt;
    }
    return history.edits[slot];
}

selection follow_made_edit(selection previous, std::optional<edit> made, solve_input const& edited)
{
    return made ? follow_edit(previous, *made, edited) : selection{};
}

selection follow_made_edit_back(selection previous, std::optional<edit> made, solve_input const& original)
{
    return made ? follow_edit_back(previous, *made, original) : selection{};
}

selection get_selection_before_preview(session const& shown)
{
    if (!shown.preview)
    {
        return shown.selected;
    }
    return follow_made_edit_back(shown.selected, shown.previewed, get_committed(shown));
}

void append_state(session& changed, solve_input state, edit made)
{
    edit_history& history = changed.history;
    std::size_t const kept_states = get_current_slot(history) + 1;
    std::size_t const kept_edits = (std::min)(kept_states - 1, history.edits.size());
    history.states.erase(std::next(history.states.begin(), static_cast<std::ptrdiff_t>(kept_states)),
                         history.states.end());
    history.edits.erase(std::next(history.edits.begin(), static_cast<std::ptrdiff_t>(kept_edits)), history.edits.end());
    history.states.push_back(std::move(state));
    history.edits.push_back(made);
    history.current = history.states.size() - 1;
}
}
}
