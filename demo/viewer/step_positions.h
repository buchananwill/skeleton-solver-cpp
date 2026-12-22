#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <string>

namespace skeleton_solver_demo::detail
{
// The step bar's positions are one for each snapshot and then the result (viewer 35).
using snapshot_count = skeleton_solver::strong_value<struct snapshot_count_tag, std::size_t>;
using step_position = skeleton_solver::strong_value<struct step_position_tag, std::size_t>; // the count: the result

// A snapshot to jump to: unlike a step, its absence means no jump and not the result.
using failed_step = skeleton_solver::strong_value<struct failed_step_tag, snapshot_index>;

enum class step_move { first, back, forward, last };

// Of the outcome whose steps are drawn: 0 for a refusal or where no outcome is shown.
[[nodiscard]] snapshot_count get_snapshot_count(session const& shown);
// A step that names no snapshot is the result.
[[nodiscard]] step_position get_step_position(std::optional<snapshot_index> step, snapshot_count count);
[[nodiscard]] std::optional<snapshot_index> get_step_at(step_position position, snapshot_count count);
// The step the move leads to: before snapshot 0 stays there, and past the last snapshot is the result (demo 32).
[[nodiscard]] std::optional<snapshot_index> move_step(std::optional<snapshot_index> step, step_move move,
                                                      snapshot_count count);
// The jump to the first failed snapshot. Nothing where there is none, or its index is beyond the snapshots and so is
// never followed (demo 35): the caller then leaves the step as it is.
[[nodiscard]] std::optional<failed_step> find_failed_step(std::optional<std::size_t> first_failed,
                                                          snapshot_count count);
// `step n / N`, N being the last snapshot's index, or `result`.
[[nodiscard]] std::string make_position_text(std::optional<snapshot_index> step, snapshot_count count);
}
