#include "step_positions.h"

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/shown_snapshot_count.h>
#include <string>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] bool names_snapshot(std::size_t index, snapshot_count count);
[[nodiscard]] step_position get_moved_position(step_position from, step_move move, snapshot_count count);

snapshot_count get_snapshot_count(session const& shown)
{
    return snapshot_count{get_shown_snapshot_count(shown).value_or(0)};
}

step_position get_step_position(std::optional<snapshot_index> step, snapshot_count count)
{
    bool const is_snapshot = step.has_value() && names_snapshot(step->value, count);
    return step_position{is_snapshot ? step->value : count.value};
}

std::optional<snapshot_index> get_step_at(step_position position, snapshot_count count)
{
    if (!names_snapshot(position.value, count))
    {
        return std::nullopt;
    }
    return snapshot_index{position.value};
}

std::optional<snapshot_index> move_step(std::optional<snapshot_index> step, step_move move, snapshot_count count)
{
    return get_step_at(get_moved_position(get_step_position(step, count), move, count), count);
}

std::optional<failed_step> find_failed_step(std::optional<std::size_t> first_failed, snapshot_count count)
{
    if (!first_failed)
    {
        return std::nullopt;
    }
    std::optional<snapshot_index> const at = get_step_at(step_position{*first_failed}, count);
    return at ? std::optional{failed_step{*at}} : std::nullopt;
}

std::string make_position_text(std::optional<snapshot_index> step, snapshot_count count)
{
    step_position const position = get_step_position(step, count);
    if (!names_snapshot(position.value, count))
    {
        return "result";
    }
    return "step " + std::to_string(position.value) + " / " + std::to_string(count.value - 1);
}

bool names_snapshot(std::size_t index, snapshot_count count)
{
    return index < count.value;
}

step_position get_moved_position(step_position from, step_move move, snapshot_count count)
{
    switch (move)
    {
    case step_move::first:
        return step_position{0};
    case step_move::back:
        return step_position{from.value > 0 ? from.value - 1 : 0};
    case step_move::forward:
        return step_position{from.value < count.value ? from.value + 1 : count.value};
    case step_move::last:
        return step_position{count.value};
    }
    return from;
}
}
