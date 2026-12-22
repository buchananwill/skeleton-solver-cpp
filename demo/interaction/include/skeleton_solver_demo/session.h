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
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
using snapshot_index = skeleton_solver::strong_value<struct snapshot_index_tag, std::size_t>;
using shown_outcome = std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_outcome const>>;

enum class shown_origin { solved, recorded };

// The session functions read these as they are made: the states are never empty, and edits[i] made states[i + 1] from
// states[i], so that undo and redo can move a selection with what it names.
struct edit_history
{
    std::vector<solve_input> states; // never empty
    std::size_t current{};
    std::vector<edit> edits;
};

struct session
{
    edit_history history;
    std::optional<solve_input> preview;                        // a drag in progress
    std::optional<edit> previewed;                             // the edit that made the preview, held with it
    std::optional<skeleton_solver_oracle::case_record> opened; // a replayed case, whole
    shown_origin origin{};                                     // the person's choice, see get_shown_origin
    std::optional<snapshot_index> step;                        // empty: the result
    selection selected;
};

[[nodiscard]] session make_session(solve_input const& input);
[[nodiscard]] session make_replay_session(skeleton_solver_oracle::case_record const& record);
[[nodiscard]] std::variant<session, source_failure> open_session(std::string const& path);

// The preview where a drag is in progress, else the history's current state.
[[nodiscard]] solve_input const& get_input(session const& shown);
// The record where the opened case is unedited and the origin is recorded, else solved: an edit hides the record and
// an undo to the first state brings it back (demo 10 and 11).
[[nodiscard]] shown_origin get_shown_origin(session const& shown);
// Nothing where no outcome is shown: before node 7 that is any input but an opened case's own, shown as recorded.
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
// A place the shown result does not hold changes nothing.
void select_diagnostic(session& changed, std::size_t place);
// The vertex or edge a shown refusal names, else its loop, else nothing.
void select_refusal(session& changed);
}
