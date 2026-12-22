#include "kept_selection.h"
#include "replay_source.h"
#include "unedited_case.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
// The history is never empty, so a current that has strayed past its end names the last state.
[[nodiscard]] std::size_t get_current_slot(edit_history const& history);
[[nodiscard]] solve_input const& get_committed(session const& shown);
[[nodiscard]] bool has_same_text(solve_input const& left, solve_input const& right);
void append_state(session& changed, solve_input state);
void move_to_state(session& changed, std::size_t slot);
}

session make_session(solve_input const& input)
{
    return {.history = {.states = {input}, .current = 0},
            .preview = std::nullopt,
            .opened = std::nullopt,
            .origin = shown_origin::solved,
            .step = std::nullopt,
            .selected = selection{}};
}

session make_replay_session(skeleton_solver_oracle::case_record const& record)
{
    return {.history = {.states = {make_solve_input(record.input)}, .current = 0},
            .preview = std::nullopt,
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

std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_outcome const>>
get_shown_outcome(session const& shown)
{
    bool const is_record_shown =
        shown.opened.has_value() && shown.origin == shown_origin::recorded && detail::is_unedited_case(shown);
    if (!is_record_shown)
    {
        return std::nullopt;
    }
    return std::cref(shown.opened->outcome);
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
    detail::append_state(changed, std::move(*edited));
    changed.selected = detail::keep_selection_after_edit(changed.selected, detail::get_committed(changed), change);
}

void preview_edit(session& changed, edit change)
{
    std::optional<solve_input> previewed = apply_edit(detail::get_committed(changed), change);
    if (!previewed)
    {
        return;
    }
    bool const is_changed = !detail::has_same_text(get_input(changed), *previewed);
    changed.preview = std::move(previewed);
    if (is_changed)
    {
        changed.selected = detail::keep_selection_after_edit(changed.selected, *changed.preview, change);
    }
}

void commit_preview(session& changed)
{
    if (!changed.preview)
    {
        return;
    }
    solve_input committing = std::move(*changed.preview);
    changed.preview.reset();
    if (!detail::has_same_text(detail::get_committed(changed), committing))
    {
        detail::append_state(changed, std::move(committing));
    }
}

void cancel_preview(session& changed)
{
    if (!changed.preview)
    {
        return;
    }
    bool const is_changed = !detail::has_same_text(*changed.preview, detail::get_committed(changed));
    changed.preview.reset();
    if (is_changed)
    {
        changed.selected = detail::keep_selection_after_change(changed.selected, detail::get_committed(changed));
    }
}

void undo_edit(session& changed)
{
    std::size_t const slot = detail::get_current_slot(changed.history);
    if (slot > 0)
    {
        detail::move_to_state(changed, slot - 1);
    }
}

void redo_edit(session& changed)
{
    std::size_t const slot = detail::get_current_slot(changed.history);
    if (slot + 1 < changed.history.states.size())
    {
        detail::move_to_state(changed, slot + 1);
    }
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

void append_state(session& changed, solve_input state)
{
    std::vector<solve_input>& states = changed.history.states;
    states.erase(std::next(states.begin(), static_cast<std::ptrdiff_t>(get_current_slot(changed.history) + 1)),
                 states.end());
    states.push_back(std::move(state));
    changed.history.current = states.size() - 1;
}

void move_to_state(session& changed, std::size_t slot)
{
    changed.preview.reset();
    changed.history.current = slot;
    changed.selected = keep_selection_after_change(changed.selected, get_committed(changed));
}
}
}
