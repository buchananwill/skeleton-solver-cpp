#pragma once

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/selection.h>
#include <string_view>

namespace skeleton_solver_demo
{
struct session;
struct solve_input;

struct entered_floor
{
    std::optional<double> value; // empty: no floor
};

// An opened case is unedited exactly when its history stands at its first state with no preview (demo 11).
[[nodiscard]] bool is_unedited_case(session const& shown);
[[nodiscard]] std::optional<skeleton_solver::vector2> find_vertex_position(solve_input const& input,
                                                                           loop_vertex chosen);
[[nodiscard]] bool holds_edge(solve_input const& input, loop_edge chosen);
// Nothing where the input has no such edge, or its loop does not give each of its edges a weight.
[[nodiscard]] std::optional<edge_weight> find_weight(solve_input const& input, loop_edge chosen);
// The loop selected, or the one that holds the selected vertex or edge.
[[nodiscard]] std::optional<skeleton_solver::loop_index> find_selected_loop(selection chosen);
// Nothing for a refusal, no shown outcome or a solve in which no snapshot failed; the index may name no snapshot.
[[nodiscard]] std::optional<std::size_t> find_first_failed_snapshot(session const& shown);
// Nothing where the text is neither empty nor a number.
[[nodiscard]] std::optional<entered_floor> parse_floor(std::string_view text);
}
