#pragma once

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>

namespace skeleton_solver_demo
{
struct solve_worker;
}

namespace skeleton_solver_tests::detail
{
// Each registers the rows of one part of `skeleton.interactive_demo.session`.
void add_history_rows();
void add_kept_selection_rows();
void add_preview_rows();
void add_opening_rows();
void add_position_rows();
void add_origin_rows();
void add_selecting_rows();

// Recorded graphs are told apart by their number of exterior nodes, which a row reads back as the shown graph's mark.
inline constexpr int result_mark = 99;

// The mark of the snapshot at this place of a recorded outcome.
[[nodiscard]] constexpr int get_snapshot_mark(int place)
{
    constexpr int first_snapshot_mark = 10;
    return first_snapshot_mark + place;
}

// The square, solved in three snapshots marked 10, 11 and 12 and a result marked 99, whose diagnostics are, in order,
// one at node 7, one at edge 5 and one with no element, and whose first failed snapshot lies beyond the snapshots.
[[nodiscard]] skeleton_solver_oracle::case_record make_solved_record();
// The same record with this many snapshots, marked from 10.
[[nodiscard]] skeleton_solver_oracle::case_record make_solved_record_of(std::size_t snapshot_count);
// The square, refused as this.
[[nodiscard]] skeleton_solver_oracle::case_record make_refused_record(skeleton_solver::input_refusal refusal);
// The square, refused for too few vertices of its outline.
[[nodiscard]] skeleton_solver_oracle::case_record make_too_few_vertices_record();

// The session of an opened case that the person has switched to show as recorded.
[[nodiscard]] skeleton_solver_demo::session make_recorded_session(skeleton_solver_oracle::case_record const& record);

// Updates the solve until the session shows its current outcome, and fails the row after 60 seconds (exit 20).
void await_current_outcome(skeleton_solver_demo::session& shown, skeleton_solver_demo::solve_worker& worker);

// Moving this vertex of loop 0 to the point.
[[nodiscard]] skeleton_solver_demo::edit make_move(int vertex, skeleton_solver::vector2 position);
// The square of the edit rows, with this vertex of its outline at the point.
[[nodiscard]] skeleton_solver_demo::solve_input make_square_moved(int vertex, skeleton_solver::vector2 position);

// Each walks its own copy of the history: the states undo can reach from the current one, all the states, and the state
// at this place counted from the first.
[[nodiscard]] std::size_t count_undoable_edits(skeleton_solver_demo::edit_history history);
[[nodiscard]] std::size_t count_states(skeleton_solver_demo::edit_history history);
[[nodiscard]] skeleton_solver_demo::solve_input get_state(skeleton_solver_demo::edit_history history,
                                                          std::size_t place);

// The number of snapshots of the outcome the session shows, or nothing where it shows none or a refusal.
[[nodiscard]] std::optional<std::size_t> find_result_snapshot_count(skeleton_solver_demo::session const& shown);
// The mark of the graph the session shows, or nothing where it shows none.
[[nodiscard]] std::optional<int> get_shown_mark(skeleton_solver_demo::session const& shown);
// The selection as `none`, `loop 0`, `vertex 0 2`, `edge 0 1`, `node 7` or `graph edge 5`.
[[nodiscard]] std::string describe_selection(skeleton_solver_demo::selection const& chosen);
}
