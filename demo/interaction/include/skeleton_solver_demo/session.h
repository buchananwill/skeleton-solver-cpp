#pragma once

#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
using snapshot_index = skeleton_solver::strong_value<struct snapshot_index_tag, std::size_t>;
using shown_outcome = std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_outcome const>>;
// The generations of a session's first request of the worker and of the request for the input as shown.
using first_generation = skeleton_solver::strong_value<struct first_generation_tag, solve_generation>;
using requested_generation = skeleton_solver::strong_value<struct requested_generation_tag, solve_generation>;

enum class shown_origin { solved, recorded };

// The states of one session's input with the current one among them, and the edit that made each state after the first,
// so that undo and redo can move a selection with what it names.
class edit_history
{
public:
    // The first and only state is the empty input.
    edit_history() = default;
    explicit edit_history(solve_input const& first);

    // Lent to be read: only commit, undo and redo change which state is current or what the states are.
    [[nodiscard]] solve_input const& get_current() const;
    // Says no more than whether every edit is undone, which is when an opened case shows its record (demo 11).
    [[nodiscard]] bool is_at_first_state() const;
    // Says no more than whether a redo would change nothing, which disables its button (viewer 36).
    [[nodiscard]] bool is_at_last_state() const;

    // Drops the states after the current one, appends this one and stands at it.
    void commit(solve_input state, edit made);
    // Each moves one state and returns the edit it took back or made again, or nothing at that end of the history.
    std::optional<edit> undo();
    std::optional<edit> redo();

private:
    std::vector<solve_input> states_{solve_input{}}; // never empty
    std::size_t current_{};                          // below states_.size()
    std::vector<edit> edits_;                        // edits_[i] made states_[i + 1] from states_[i]
};

struct session
{
    edit_history history;
    std::optional<solve_input> preview;                        // a drag in progress
    std::optional<edit> previewed;                             // the edit that made the preview, held with it
    std::optional<skeleton_solver_oracle::case_record> opened; // a replayed case, whole
    std::optional<first_generation> first;
    std::optional<requested_generation> requested; // empty from each change of the input
    std::optional<solved_outcome> solved;          // the newest to arrive, current or earlier
    std::vector<std::string> differences;          // a current solved against opened
    shown_origin origin{};                         // the person's choice, see get_shown_origin
    std::optional<snapshot_index> step;            // empty: the result
    selection selected;
};

[[nodiscard]] session make_session(solve_input const& input);
// The record's input, shown as solved until the person switches to the record (demo 10).
[[nodiscard]] session make_replay_session(skeleton_solver_oracle::case_record const& record);
[[nodiscard]] std::variant<session, source_failure> open_session(std::string const& path);

// The preview where a drag is in progress, else the history's current state.
[[nodiscard]] solve_input const& get_input(session const& shown);
// The record where the opened case is unedited and the origin is recorded, else solved: an edit hides the record and
// an undo to the first state brings it back (demo 10 and 11).
[[nodiscard]] shown_origin get_shown_origin(session const& shown);
// The record where it is shown as recorded, else the newest live outcome to arrive, which may be of an earlier input
// (worker 16); nothing where there is neither.
[[nodiscard]] shown_outcome get_shown_outcome(session const& shown);
// The shown step's graph, or the result's where the step names no snapshot; nothing for a refusal or no outcome.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::graph const>> get_shown_graph(session const& shown);

// A preview is a drag in progress, and one rule governs it: an operation the session accepts drops it, even where the
// operation changes nothing (an undo or a redo at an end of the history), and an operation it refuses keeps it.
// make_edit refuses an edit that names what the input does not hold; preview_edit is accepted on the same terms and
// replaces the preview where it is.
void make_edit(session& changed, edit change);
void preview_edit(session& changed, edit change);
void commit_preview(session& changed);
void cancel_preview(session& changed);
void undo_edit(session& changed);
void redo_edit(session& changed);

// A step past the last snapshot is the result. The window forms no index for a step before snapshot 0 or for a jump
// to a failed snapshot beyond the snapshots, so that the person stays where they are (demo 32 and 35).
void show_step(session& changed, std::optional<snapshot_index> step);
// The recorded origin is refused unless a case is opened and unedited.
void show_origin(session& changed, shown_origin origin);
void select_element(session& changed, selection element);
// The element of the shown result's diagnostic at this place, selected at the result, or nothing where it names none.
// A place the shown result does not hold changes nothing, as does every place while solving.
void select_diagnostic(session& changed, std::size_t place);
// The vertex or edge a shown refusal names, else its loop, else nothing; while solving it changes nothing.
void select_refusal(session& changed);
}
