#include "step_checks.h"

#include "step_positions.h"

#include <skeleton_solver/strong_value.h>

#include <array>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::snapshot_index;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::detail::failed_step;
using skeleton_solver_demo::detail::snapshot_count;
using skeleton_solver_demo::detail::step_move;

// A role of its own, so that a row's expectation cannot be written where its input belongs.
using expected_step = skeleton_solver::strong_value<struct expected_step_tag, std::optional<snapshot_index>>;
using expected_text = skeleton_solver::strong_value<struct expected_text_tag, std::string_view>;

struct move_row
{
    std::string_view name;
    std::optional<snapshot_index> step;
    step_move move;
    snapshot_count count;
    expected_step expected;
};

struct jump_row
{
    std::string_view name;
    std::optional<std::size_t> first_failed;
    snapshot_count count;
    expected_step expected;
};

struct text_row
{
    std::string_view name;
    std::optional<snapshot_index> step;
    snapshot_count count;
    expected_text expected;
};

// Of fifteen snapshots the positions are 0 to 14 and then the result, which has no index.
inline constexpr snapshot_count fifteen{15};
inline constexpr snapshot_count none{0};

inline constexpr std::array<move_row, 13> move_rows{{
    {.name = "back from the result",
     .step = std::nullopt,
     .move = step_move::back,
     .count = fifteen,
     .expected = expected_step{snapshot_index{14}}},
    {.name = "back within the snapshots",
     .step = snapshot_index{7},
     .move = step_move::back,
     .count = fifteen,
     .expected = expected_step{snapshot_index{6}}},
    {.name = "back before snapshot 0 stays there",
     .step = snapshot_index{0},
     .move = step_move::back,
     .count = fifteen,
     .expected = expected_step{snapshot_index{0}}},
    {.name = "forward within the snapshots",
     .step = snapshot_index{7},
     .move = step_move::forward,
     .count = fifteen,
     .expected = expected_step{snapshot_index{8}}},
    {.name = "forward past the last snapshot is the result",
     .step = snapshot_index{14},
     .move = step_move::forward,
     .count = fifteen,
     .expected = expected_step{std::nullopt}},
    {.name = "forward at the result stays there",
     .step = std::nullopt,
     .move = step_move::forward,
     .count = fifteen,
     .expected = expected_step{std::nullopt}},
    {.name = "first from the result",
     .step = std::nullopt,
     .move = step_move::first,
     .count = fifteen,
     .expected = expected_step{snapshot_index{0}}},
    {.name = "last is the result",
     .step = snapshot_index{3},
     .move = step_move::last,
     .count = fifteen,
     .expected = expected_step{std::nullopt}},
    {.name = "back from a step beyond the snapshots, which shows the result",
     .step = snapshot_index{99},
     .move = step_move::back,
     .count = fifteen,
     .expected = expected_step{snapshot_index{14}}},
    {.name = "back without a snapshot",
     .step = std::nullopt,
     .move = step_move::back,
     .count = none,
     .expected = expected_step{std::nullopt}},
    {.name = "first without a snapshot",
     .step = std::nullopt,
     .move = step_move::first,
     .count = none,
     .expected = expected_step{std::nullopt}},
    {.name = "forward without a snapshot",
     .step = std::nullopt,
     .move = step_move::forward,
     .count = none,
     .expected = expected_step{std::nullopt}},
    {.name = "last without a snapshot",
     .step = std::nullopt,
     .move = step_move::last,
     .count = none,
     .expected = expected_step{std::nullopt}},
}};

inline constexpr std::array<jump_row, 6> jump_rows{{
    {.name = "no failed snapshot",
     .first_failed = std::nullopt,
     .count = fifteen,
     .expected = expected_step{std::nullopt}},
    {.name = "the first snapshot", .first_failed = 0U, .count = fifteen, .expected = expected_step{snapshot_index{0}}},
    {.name = "the last snapshot", .first_failed = 14U, .count = fifteen, .expected = expected_step{snapshot_index{14}}},
    {.name = "the count is beyond the snapshots",
     .first_failed = 15U,
     .count = fifteen,
     .expected = expected_step{std::nullopt}},
    {.name = "far beyond the count", .first_failed = 99U, .count = fifteen, .expected = expected_step{std::nullopt}},
    {.name = "without a snapshot", .first_failed = 0U, .count = none, .expected = expected_step{std::nullopt}},
}};

inline constexpr std::array<text_row, 4> text_rows{{
    {.name = "a snapshot", .step = snapshot_index{14}, .count = fifteen, .expected = expected_text{"step 14 / 14"}},
    {.name = "the first snapshot",
     .step = snapshot_index{0},
     .count = fifteen,
     .expected = expected_text{"step 0 / 14"}},
    {.name = "the result", .step = std::nullopt, .count = fifteen, .expected = expected_text{"result"}},
    {.name = "no snapshot", .step = std::nullopt, .count = none, .expected = expected_text{"result"}},
}};

[[nodiscard]] source_failure make_step_failure(std::string_view row);
[[nodiscard]] std::optional<source_failure> find_failed_move_row();
[[nodiscard]] std::optional<source_failure> find_failed_jump_row();
[[nodiscard]] std::optional<source_failure> find_failed_text_row();

source_failure make_step_failure(std::string_view row)
{
    return source_failure{.message = "step row \"" + std::string{row} + "\" gave another answer"};
}

std::optional<source_failure> find_failed_move_row()
{
    for (move_row const& row : move_rows)
    {
        if (skeleton_solver_demo::detail::move_step(row.step, row.move, row.count) != row.expected.value)
        {
            return make_step_failure(row.name);
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_jump_row()
{
    for (jump_row const& row : jump_rows)
    {
        std::optional<failed_step> const jump =
            skeleton_solver_demo::detail::find_failed_step(row.first_failed, row.count);
        std::optional<snapshot_index> const found = jump ? std::optional{jump->value} : std::nullopt;
        if (found != row.expected.value)
        {
            return make_step_failure(row.name);
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_text_row()
{
    for (text_row const& row : text_rows)
    {
        if (skeleton_solver_demo::detail::make_position_text(row.step, row.count) != row.expected.value)
        {
            return make_step_failure(row.name);
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_step_row()
{
    if (std::optional<source_failure> failed = find_failed_move_row())
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_jump_row())
    {
        return failed;
    }
    return find_failed_text_row();
}
}
